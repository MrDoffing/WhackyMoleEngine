#include "pch.h"
#include "MarchingCubeHandler.h"
#include "Profiler.h"
#include "ThreadPool.h"
#include "L_System.h"
#include "CaveCarver.h"
#include "Physics.h"
#include "Graphics.h"
#include "Scene.h"

void MarchingCubeHandler::initDataTexture(int sizeX, int sizeY, int sizeZ)
{
	// Round down to multiple of the amount of MarchingCubes. Don't want to handle exception cases at ends right now
	m_sizeX = sizeX - (sizeX % s_nrCubes);
	m_sizeY = sizeY - (sizeY % s_nrCubes);
	m_sizeZ = sizeZ - (sizeZ % s_nrCubes);
	m_totalSize = m_sizeX * m_sizeY * m_sizeZ;

	std::shared_ptr<TERRAINDATATYPE[]> sp(new TERRAINDATATYPE[m_totalSize]);
	m_terrainData.swap(sp);

	float longest = (float)max(max(m_sizeX, m_sizeY), m_sizeZ);
	rescale(float3(m_sizeX / longest, m_sizeY / longest, m_sizeZ / longest));
}

void MarchingCubeHandler::setTerrainPixel(int x, int y, int z, TERRAINDATATYPE value)
{
	int index = x + y * m_sizeX + z * m_sizeX * m_sizeY;
	if (0 <= index && index < m_totalSize)
		m_terrainData[index] = value;
}

TERRAINDATATYPE MarchingCubeHandler::getTerrainPixel(int x, int y, int z) const
{
	int index = x + y * m_sizeX + z * m_sizeX * m_sizeY;
	if (0 <= index && index < m_totalSize)
		return m_terrainData[index];
	else
		return 100;
}

float3 MarchingCubeHandler::translateWorldToDataSpace(float3 worldPos)
{
	// translate worldPos to terrainData's local position. (Assumes terrain is not rotated)	
	float4x4 invWorldMat = getMatrix().Invert();


	// worldSpace [-inf, inf] to localSpace [0, 1]
	float4 pos = float4(worldPos.x, worldPos.y, worldPos.z, 1);
	pos = float4::Transform(pos, invWorldMat);
	// localSpace to dataSpace [0, m_sizeX/Y/Z]
	float4 dataSizes((float)m_sizeX, (float)m_sizeY, (float)m_sizeZ, 1);
	pos *= dataSizes;
	return float3(pos.x, pos.y, pos.z);
}

void MarchingCubeHandler::_draw(const float4x4& matrix)
{
	// fetch frustum planes
	Camera& camera = Graphics::getInstance()->getActiveCamera();
	FrustumPlanes fp(camera.getBoundingFrustum());
	// transform to local space
	fp.Transform(getMatrix().Invert()); // transform frustum planes to local space
	// cull octree
	std::vector<MarchingCube**> cubes;
	m_octree.cullElements(fp, cubes);
	// draw chunks
	bool scannerActive = (m_scannerAnimationTimer < 1);
	for (size_t i = 0; i < cubes.size(); i++) 
	{
		(*cubes[i])->setScannerState(scannerActive);
		(*cubes[i])->draw(matrix);
	}
}

MarchingCubeHandler::MarchingCubeHandler()
{
	m_sizeX = 0;
	m_sizeY = 0;
	m_sizeZ = 0;
	m_totalSize = 0;

	m_surfaceValue = 126.f;
	m_destroyValue = 255.f;

	m_mcsActor = makeVec3D<physx::PxRigidDynamic*>(s_nrCubes, nullptr);
}

MarchingCubeHandler::~MarchingCubeHandler()
{
}

void MarchingCubeHandler::init(int sizeX, int sizeY, int sizeZ, float scale)
{
	setScale(scale);
	initDataTexture(sizeX, sizeY, sizeZ);
	initCubes();
	initOctree();
}

#include "Controls.h"
void MarchingCubeHandler::update(double dt)
{

	// Scanner imgui properties
	/*if (ImGui::Begin("Scanner Properties")) {
		ImGui::PushItemWidth(100);
		ImGui::InputFloat("Time", &m_scannerAnimationLength);
		ImGui::InputFloat("Animation Power", &m_scannerAnimationPower);
		ImGui::InputFloat("Forward Falloff Distance", &m_scannerForwardFalloffDistance);
		ImGui::InputFloat("Range", &m_scannerMaxDistance);
		ImGui::SliderFloat("Transparency Falloff Threshold", &m_scannerTransparencyFalloffThreshold, 0, 1);
		ImGui::ColorEdit3("Color Front", (float*)&m_cbuffer_scannerProperties.colorFront);
		ImGui::ColorEdit3("Color Side", (float*)&m_cbuffer_scannerProperties.colorSide);
		ImGui::PopItemWidth();
	}
	ImGui::End();*/

	bool scannerActive = (m_scannerAnimationTimer < 1.f);
	if (scannerActive)
	{
		// Active
		// Scanner Animation
		m_scannerAnimationTimer = Clamp<float>(m_scannerAnimationTimer + (float)dt / m_scannerAnimationLength, 0, 1); // update timer
		float scanAnimation = 1 - pow(1 - sin(m_scannerAnimationTimer * DirectX::XM_PI / 2.f), m_scannerAnimationPower);
		m_cbuffer_scannerProperties.radiusMid = scanAnimation * m_scannerMaxDistance;
		m_cbuffer_scannerProperties.radiusMax = m_cbuffer_scannerProperties.radiusMid + m_scannerForwardFalloffDistance;
		m_cbuffer_scannerProperties.radiusMin = 0;
		m_cbuffer_scannerProperties.transparency = 1 - Clamp<float>((m_scannerAnimationTimer - m_scannerTransparencyFalloffThreshold) / (1 - m_scannerTransparencyFalloffThreshold), 0, 1);
		m_cbuffer_scannerProperties.updateBuffer();
	}
	else {
		// Inactive
		// Scanner Activation
		bool scanReady = (m_scannerCooldownTimer == 0);
		if (scanReady)
		{
			if (Controls::controlDown(Controls::ControlFunction::SCAN) && isLinked()) {
				// Activated
				AudioController::getInstance()->play("scan");
				m_scannerAnimationTimer = 0; // reset animation
				m_scannerCooldownTimer = m_scannerCooldown; // reset cooldown
				float3 vpos = float3::Transform(getScene()->m_player.getPosition(), Graphics::getInstance()->getActiveCamera().getViewMatrix());
				m_cbuffer_scannerProperties.origin = vpos; // set scan origin
			}
		}
		else
			m_scannerCooldownTimer = max(m_scannerCooldownTimer - (float)dt, 0); // Scanner Cooldown
	}
}

void MarchingCubeHandler::initOctree()
{
	float3 worldStride(float3(1, 1, 1) / s_nrCubes); // local chunk size
	size_t cap = (size_t)pow(s_nrCubes, 3); // element count
	int branching = (int)floor(log2(s_nrCubes)); // optimal branching steps
	m_octree.initilize(DirectX::BoundingBox(float3(0.5f), float3(0.5f)), branching, 1, cap);
	for (size_t x = 0; x < s_nrCubes; x++)
	{
		for (size_t y = 0; y < s_nrCubes; y++)
		{
			for (size_t z = 0; z < s_nrCubes; z++)
			{
				float3 pos = float3((float)x, (float)y, (float)z) * worldStride;
				float3 size = worldStride;
				DirectX::BoundingBox bb(pos + size * 0.5f, size * 0.5f);
				m_octree.add(bb, &m_mcs[x][y][z], false);
			}
		}
	}
}

struct CubeIntersection {
	MarchingCube* cube = nullptr;
	float distance = 0;
};
/* function for sorting with qsort */
int compareCubeIntersections(const void* a, const void* b)
{
	float va = (*(CubeIntersection*)a).distance;
	float vb = (*(CubeIntersection*)b).distance;
	if (va < vb)
		return -1;
	else if (va > vb)
		return 1;
	return 0;
}
bool MarchingCubeHandler::raycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	if (rayDirection.Length() == 0 || distance <= 0.0001f)
		return false;

	// Get matrices
	float4x4 mWorld = getMatrix();
	float4x4 mInvWorld = mWorld.Invert();
	float4x4 mInvTraWorld = mInvWorld.Transpose();
	// Transform to local space
	float3 lrayPos = float3::Transform(rayPosition, mInvWorld);
	float3 lrayPosDest = float3::Transform(rayPosition + rayDirection * distance, mInvWorld);
	float3 lrayDir = lrayPosDest - lrayPos;
	float lrayDistance = lrayDir.Length();
	lrayDir /= lrayDistance;
	// cull octree
	std::vector<MarchingCube**> cubes;
	float octreeDistance = lrayDistance;
	m_octree.cullElements(lrayPos, lrayDir, octreeDistance, cubes);
	m_rayInfo.totalCubes = (size_t)pow(s_nrCubes, 3);
	m_rayInfo.culledCubes = cubes.size();

	// check intersected cubes
	std::vector<CubeIntersection> intersectedCubes;
	intersectedCubes.reserve(cubes.size());
	for (size_t i = 0; i < cubes.size(); i++)
	{
		float cubeDistance = 0;
		DirectX::BoundingBox cubeBB = (*cubes[i])->getBoundingBox();
		if (cubeBB.Contains(lrayPos) || (cubeBB.Intersects(lrayPos, lrayDir, cubeDistance) && cubeDistance < lrayDistance))
		{
			if (cubeDistance <= lrayDistance)
			{
				CubeIntersection cubeTest;
				cubeTest.cube = *cubes[i];
				cubeTest.distance = cubeDistance;
				intersectedCubes.push_back(cubeTest);
			}
		}
	}
	// sort intersected cubes
	qsort(intersectedCubes.data(), intersectedCubes.size(), sizeof(CubeIntersection), compareCubeIntersections);
	m_rayInfo.rayIntersectedCubes = intersectedCubes.size();

	// raycast against sorted cubes
	size_t triTests = 0;
	size_t triTotal = 0;
	float tmin = -1;
	float3 lPoint, lNormal;
	int iterations = 0;
	for (size_t i = 0; i < intersectedCubes.size(); i++)
	{
		iterations++;
		triTotal += intersectedCubes[i].cube->getVertexData().size() / 3;
		MarchingCube* cube = intersectedCubes[i].cube;
		float lrayCubeDistance = lrayDistance;
		float3 cubeIntersectionPoint, cubeIntersectionNormal;
		if (cube->raycast(lrayPos, lrayDir, lrayCubeDistance, cubeIntersectionPoint, cubeIntersectionNormal, triTests))
		{
			// hit
			if (tmin == -1 || lrayCubeDistance < tmin)
			{
				tmin = lrayCubeDistance;
				lPoint = cubeIntersectionPoint;
				lNormal = cubeIntersectionNormal;
				break; // can break as this is the closest triangle
			}
		}
	}
	m_rayInfo.loopIterations = iterations;
	m_rayInfo.totalTriangles = triTotal;
	m_rayInfo.culledTriangles = triTests;

	// calculate result
	if (tmin != -1)
	{
		// position
		intersectionPosition = float3::Transform(lPoint, mWorld);
		// normal
		intersectionNormal = float3::TransformNormal(lNormal, mInvTraWorld);
		intersectionNormal.Normalize();
		// distance
		distance = (intersectionPosition - rayPosition).Length();
		return true; // hit 
	}
	else
		return false; // miss
}

bool MarchingCubeHandler::shortRaycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	if (rayDirection.Length() == 0 || distance <= 0.0001f)
		return false;

	// Get matrices
	float4x4 mWorld = getMatrix();
	float4x4 mInvWorld = mWorld.Invert();
	float4x4 mInvTraWorld = mInvWorld.Transpose();
	// Transform to local space
	float3 lrayPos = float3::Transform(rayPosition, mInvWorld);
	float3 lrayPosDest = float3::Transform(rayPosition + rayDirection * distance, mInvWorld);
	float3 lrayDir = lrayPosDest - lrayPos;
	float lrayDistance = lrayDir.Length();
	lrayDir /= lrayDistance;

	// find chunks
	float3 cubeSize = float3(1.f) / s_nrCubes;
	float3 cube1IdxF = lrayPos / cubeSize;
	float3 cube2IdxF = lrayPosDest / cubeSize;
	int3 cube1Idx((int)cube1IdxF.x, (int)cube1IdxF.y, (int)cube1IdxF.z);
	int3 cube2Idx((int)cube2IdxF.x, (int)cube2IdxF.y, (int)cube2IdxF.z);
	int3 cubeMinIdx(min(cube1Idx.x, cube2Idx.x), min(cube1Idx.y, cube2Idx.y), min(cube1Idx.z, cube2Idx.z));
	int3 cubeMaxIdx(max(cube1Idx.x, cube2Idx.x), max(cube1Idx.y, cube2Idx.y), max(cube1Idx.z, cube2Idx.z));
	cubeMinIdx = int3(Clamp(cubeMinIdx.x, 0, s_nrCubes - 1), Clamp(cubeMinIdx.y, 0, s_nrCubes - 1), Clamp(cubeMinIdx.z, 0, s_nrCubes - 1));
	cubeMaxIdx = int3(Clamp(cubeMaxIdx.x, 0, s_nrCubes - 1), Clamp(cubeMaxIdx.y, 0, s_nrCubes - 1), Clamp(cubeMaxIdx.z, 0, s_nrCubes - 1));

	// Ray cast chunks
	size_t triTests = 0;
	float tmin = -1;
	float3 lPoint, lNormal;
	for (size_t x = cubeMinIdx.x; x <= cubeMaxIdx.x; x++)
	{
		for (size_t y = cubeMinIdx.y; y <= cubeMaxIdx.y; y++)
		{
			for (size_t z = cubeMinIdx.z; z <= cubeMaxIdx.z; z++)
			{
				MarchingCube* cube = &m_mcs[x][y][z];
				float lrayCubeDistance = lrayDistance;
				float3 cubeIntersectionPoint, cubeIntersectionNormal;
				if (cube->raycast(lrayPos, lrayDir, lrayCubeDistance, cubeIntersectionPoint, cubeIntersectionNormal, triTests))
				{
					// hit
					if (tmin == -1 || lrayCubeDistance < tmin)
					{
						tmin = lrayCubeDistance;
						lPoint = cubeIntersectionPoint;
						lNormal = cubeIntersectionNormal;
					}
				}
			}
		}
	}

	// calculate result
	if (tmin != -1)
	{
		// position
		intersectionPosition = float3::Transform(lPoint, mWorld);
		// normal
		intersectionNormal = float3::TransformNormal(lNormal, mInvTraWorld);
		intersectionNormal.Normalize();
		// distance
		distance = (intersectionPosition - rayPosition).Length();
		return true; // hit 
	}
	else
		return false; // miss
}

void MarchingCubeHandler::initCubes()
{
	m_cbuffer_scannerProperties.init();

	int3 dataStride(m_sizeX / s_nrCubes, m_sizeY / s_nrCubes, m_sizeZ / s_nrCubes);
	int3 startDataPos;

	float3 worldStride(float3(1, 1, 1) / s_nrCubes);

	// set static members
	MarchingCube::setNrCubes(s_nrCubes);
	MarchingCube::setTerrainData(m_terrainData);

	// init cubes
	for (int z = 0; z < s_nrCubes; z++)
	{
		startDataPos.z = z * dataStride.z;
		for (int y = 0; y < s_nrCubes; y++)
		{
			startDataPos.y = y * dataStride.y;
			for (int x = 0; x < s_nrCubes; x++)
			{
				startDataPos.x = x * dataStride.x;

				m_mcs[x][y][z].setStartDataPos(startDataPos);
				m_mcs[x][y][z].move(float3((float)x, (float)y, (float)z) * worldStride);
				m_mcs[x][y][z].setScale(worldStride);
				m_mcs[x][y][z].setDataSizes(dataStride);
				m_mcs[x][y][z].setScannerBuffer(m_cbuffer_scannerProperties);
			}
		}
	}
}

// todo: figure out multithreading.
// todo: GPU alternative
void MarchingCubeHandler::runAllMarchingCubes()
{
	Profiler::start("RunAllMarchingCubes_thread_1_loop");
	ThreadPool* tp = ThreadPool::getInstance();
	for (int z = 0; z < s_nrCubes; z++)
	{
		tp->queue([this, z] {
			for (int y = 0; y < s_nrCubes; y++)
			{
				for (int x = 0; x < s_nrCubes; x++)
				{
					m_mcs[x][y][z].runMarchingCubes();
				}
			}
			});
	}
	tp->WaitForAll();
	m_marchingCubeQueue.clear();
	Profiler::stop();

	//Profiler::start("RunAllMarchingCubes_thread_2_loop");
	//
	//for (int z = 0; z < s_nrCubes; z++)
	//{
	//	for (int y = 0; y < s_nrCubes; y++)
	//	{
	//		tp->queue([this, y, z] {
	//			for (int x = 0; x < s_nrCubes; x++)
	//			{
	//				m_mcs[x][y][z].runMarchingCubes();
	//			}
	//			});
	//	}
	//}
	//m_marchingCubeQueue.clear();
	//tp->WaitForAll();
	//Profiler::stop();
	//
	//Profiler::start("RunAllMarchingCubes_thread_3_loop");
	//for (int z = 0; z < s_nrCubes; z++)
	//{
	//	for (int y = 0; y < s_nrCubes; y++)
	//	{
	//		for (int x = 0; x < s_nrCubes; x++)
	//		{
	//			tp->queue([this, x, y, z] {
	//				m_mcs[x][y][z].runMarchingCubes();
	//				});
	//		}
	//	}
	//}
	//m_marchingCubeQueue.clear();
	//tp->WaitForAll();
	//Profiler::stop();
}

void MarchingCubeHandler::runQueuedMarchingCubes()
{
	Profiler::start("RunQueuedMarchingCubes");

	ThreadPool* tp = ThreadPool::getInstance();
	while (!m_marchingCubeQueue.empty())
	{
		int3 id = m_marchingCubeQueue.back();
		m_marchingCubeQueue.pop_back();
		tp->queue([this, id] {

			m_mcs[id.x][id.y][id.z].runMarchingCubes();
			});
	}

	tp->WaitForAll();
	Profiler::stop();
}

void MarchingCubeHandler::runAllMarchingCubes(Physics& physics)
{
	Profiler::start("RunAllMarchingCubes_with_Physics");
	// Erase all previous actors (when recreating terrain)
	for (int z = 0; z < s_nrCubes; z++)
	{
		for (int y = 0; y < s_nrCubes; y++)
		{
			for (int x = 0; x < s_nrCubes; x++)
			{
				if (m_mcsActor[x][y][z] != nullptr)
				{
					m_mcsActor[x][y][z]->userData = nullptr;
					physics.removeActor(m_mcsActor[x][y][z]);
					m_mcsActor[x][y][z] = nullptr;

				}
			}
		}
	}

	// create mesh
	ThreadPool* tp = ThreadPool::getInstance();
	for (int z = 0; z < s_nrCubes; z++)
	{
		tp->queue([this, z] {
			for (int y = 0; y < s_nrCubes; y++)
			{
				for (int x = 0; x < s_nrCubes; x++)
				{
					m_mcs[x][y][z].runMarchingCubes();
				}
			}
			});
	}
	tp->WaitForAll();
	m_marchingCubeQueue.clear();

	// create collider mesh
	setTriangleMeshes(physics);
	Profiler::stop();
}

void MarchingCubeHandler::runQueuedMarchingCubes(Physics& physics)
{
	Profiler::start("RunQueuedMarchingCubes");
	Profiler::start("Marching cube");

	ThreadPool* tp = ThreadPool::getInstance();
	std::mutex mutex;
	size_t size = m_marchingCubeQueue.size();
	for (size_t i = 0; i < size; i++)
	{
		int3 id = m_marchingCubeQueue[i];
		tp->queue([this, id, &physics, &mutex] {
			//	// remove old actor
			//if (m_mcsActor[id.x][id.y][id.z] != nullptr)
			//{
			//	mutex.lock();
			//	physics.getScene()->removeActor(*m_mcsActor[id.x][id.y][id.z]);
			//	mutex.unlock();
			//}

			// update terrain mesh
			m_mcs[id.x][id.y][id.z].runMarchingCubes();

			// update terrain collider mesh
			//float4 pos = float4(0, 0, 0, 1);
			//pos = pos.Transform(pos, XMMatrixMultiply(m_mcs[id.x][id.y][id.z].getMatrix(), this->getMatrix()));
			//float3 correctPos(pos.x, pos.y, pos.z);

			//std::vector<float3> vec = m_mcs[id.x][id.y][id.z].getVertexPositions();
			//mutex.lock();
			//m_mcsActor[id.x][id.y][id.z] = physics.generateTriangleMeshCollider(vec, correctPos, m_mcs[id.x][id.y][id.z].getScale() * this->getScale());
			//mutex.unlock();
			});
	}
	tp->WaitForAll();
	Profiler::stop();
	// todo:: multithread mesh cooking	- tried it but didn't get any observable performance boost. 
	// Keeping it single threaded for now for readabilit and easier profiling

	Profiler::start("uppdate collider mesh");
	for (size_t i = 0; i < size; i++)
	{
		int3 id = m_marchingCubeQueue[i];
		// remove old actor
		if (m_mcsActor[id.x][id.y][id.z] != nullptr)
		{
			m_mcsActor[id.x][id.y][id.z]->userData = nullptr;
			physics.removeActor(m_mcsActor[id.x][id.y][id.z]);
		}

		// insert new actor
		float3 pos = float3(0, 0, 0);
		pos = float3::Transform(pos, XMMatrixMultiply(m_mcs[id.x][id.y][id.z].getMatrix(), this->getMatrix()));

		std::vector<float3> vec = m_mcs[id.x][id.y][id.z].getVertexPositions();
		m_mcsActor[id.x][id.y][id.z] = physics.generateTriangleMeshCollider(vec, pos, m_mcs[id.x][id.y][id.z].getScale() * this->getScale());
		//m_mcsActor[id.x][id.y][id.z]->userData = nullptr;
	}
	m_marchingCubeQueue.clear();
	Profiler::stop();
	Profiler::stop();
	//if (size > 0)
	//	std::cout << "terrain is " << getTriangleMeshSize() / 1000000.f << "M bytes\n";
}

// Old singlethread variants
void MarchingCubeHandler::runAllMarchingCubesSingleThread()
{
	Profiler::start("RunAllMarchingCubes_Single");
	for (int z = 0; z < s_nrCubes; z++)
	{
		for (int y = 0; y < s_nrCubes; y++)
		{
			for (int x = 0; x < s_nrCubes; x++)
			{
				m_mcs[x][y][z].runMarchingCubes();
			}
		}
	}
	m_marchingCubeQueue.clear();
	Profiler::stop();
}

void MarchingCubeHandler::runQueuedMarchingCubesSingleThread()
{
	Profiler::start("RunAllMarchingCubes_Single");
	while (!m_marchingCubeQueue.empty())
	{
		int3 id = m_marchingCubeQueue.back();
		m_marchingCubeQueue.pop_back();

		m_mcs[id.x][id.y][id.z].runMarchingCubes();
	}
	Profiler::stop();
}

void MarchingCubeHandler::setTerrainData(int sizeX, int sizeY, int sizeZ, TERRAINDATATYPE arr[])
{
	m_sizeX = sizeX;
	m_sizeY = sizeY;
	m_sizeZ = sizeZ;
	m_totalSize = m_sizeX * m_sizeY * m_sizeZ;

	std::shared_ptr<TERRAINDATATYPE[]> sp(arr);
	m_terrainData.swap(sp);
}

void MarchingCubeHandler::setTerrainData(int sizeX, int sizeY, int sizeZ, std::shared_ptr<TERRAINDATATYPE[]> sp)
{
	m_sizeX = sizeX;
	m_sizeY = sizeY;
	m_sizeZ = sizeZ;
	m_totalSize = m_sizeX * m_sizeY * m_sizeZ;
	m_terrainData = sp;
}

const std::vector<CaveCarver::StructurePoint>& MarchingCubeHandler::getStructurePoints() const
{
	return m_structurePoints;
}

const std::vector<float3>& MarchingCubeHandler::getPlayerSpawnPositions() const
{
	return m_playerSpawnPositions;
}

void MarchingCubeHandler::drawStructurePoints()
{
	for (auto point : m_structurePoints)
	{
		float4x4 translation = float4x4::CreateTranslation(point.pos + getPosition());
		float4x4 scale = float4x4::CreateScale(point.radius);
		float4x4 mat = scale * translation;

		Graphics::getInstance()->debugDraw_model("sphere.fbx", mat, float3::One);
	}
}

void MarchingCubeHandler::generateData_sphere()
{
	float boundSize = 10;
	float planetRadius = 4;
	float3 id;
	float3 dataSizeMinusOne((float)m_sizeX - 1, (float)m_sizeY - 1, (float)m_sizeZ - 1);

	for (int iz = 0; iz < m_sizeZ; iz++)
	{
		id.z = (float)iz;
		for (int iy = 0; iy < m_sizeY; iy++)
		{
			id.y = (float)iy;
			for (int ix = 0; ix < m_sizeX; ix++)
			{
				id.x = (float)ix;

				// Sphere
				float3 worldPos = ((id / dataSizeMinusOne) - float3(0.5, 0.5, 0.5)) * boundSize;
				float distFromCentre = worldPos.Length();
				float mapValue = distFromCentre - planetRadius;
				setTerrainPixel(ix, iy, iz, (TERRAINDATATYPE)mapValue);

			}
		}
	}
}

void MarchingCubeHandler::generateData_cheese()
{
	for (float iz = 0; iz < m_sizeZ; iz++)
	{
		for (float iy = 0; iy < m_sizeY; iy++)
		{
			for (float ix = 0; ix < m_sizeX; ix++)
			{
				float radius = (m_sizeX + m_sizeZ) / 2.f;
				float angle = 3 / 3.5f;
				float2 pos(ix, iz);
				float2 posNorm(pos);
				posNorm.Normalize();
				float2 one(1, 1);
				one.Normalize();

				if (pos.Length() < radius && posNorm.Dot(one) > angle)
					setTerrainPixel((int)roundf(ix), (int)roundf(iy), (int)roundf(iz), 0);
				else
					setTerrainPixel((int)roundf(ix), (int)roundf(iy), (int)roundf(iz), (TERRAINDATATYPE)m_destroyValue);

				if (iy == 0 || (m_sizeY * 0.6) < iy)
					setTerrainPixel((int)roundf(ix), (int)roundf(iy), (int)roundf(iz), (TERRAINDATATYPE)m_destroyValue);
			}
		}
	}

	//Create cheese holes
	for (size_t i = 0; i < 70; i++)
	{
		float x = RandomFloat(0.0f, getScale().x);
		float y = RandomFloat(0.0f, getScale().y);
		float z = RandomFloat(0.0f, getScale().z);
		float radius = RandomFloat(getScale().x * 0.01f, getScale().x * 0.07f);;
		destroySphere(float3(x, y, z), radius);
	}
}

void MarchingCubeHandler::generateData_fill()
{
	memset(m_terrainData.get(), 0, m_totalSize);

	// comment out in final release. Draws a boundry around the cube

	/*
	for (float iz = 0; iz < m_sizeZ; iz++)
	{
		for (float iy = 0; iy < m_sizeY; iy++)
		{
			for (float ix = 0; ix < m_sizeX; ix++)
			{
				//if (((ix * iy < 20) || (ix == m_sizeX - 2) || (iy == m_sizeY - 2) || (iz == m_sizeZ - 2)) && sin(ix + iy + iz) < 0)
				//setTerrainPixel((int)roundf(ix), (int)roundf(iy), (int)roundf(iz), (TERRAINDATATYPE)m_destroyValue);
				}
		}
	}
	*/

}

void MarchingCubeHandler::generateData_testCave(int nrOfPlayers, unsigned int seed)
{
	Profiler::start("GenerateData_testCave");
	generateData_fill();
	L_System ls;
	CaveCarver cc;
	std::string str;

	float sx = getScale().x;
	float sy = getScale().y;
	float sz = getScale().z;

	// define spawnpoints, in range [0,1] later multiplied with scale (placement temp until we decide something better) 	// |407|
	m_playerSpawnPositions =																									// |2 3|
	{																														// |615|
		{0.5f, 0.8f, 0.8f}, {0.5f, 0.8f, 0.2f}, {0.2f, 0.8f, 0.5f}, {0.8f, 0.8f, 0.5f},
		{0.2f, 0.7f, 0.8f}, {0.8f, 0.7f, 0.2f}, {0.2f, 0.7f, 0.2f}, {0.8f, 0.7f, 0.8f}
	};

	//for (size_t i = 0; i < nrOfPlayers; i++)
	//{
	//	m_playerSpawnPositions.push_back(playerSpawns[i]);
	//}


	// initiate cave L-system
	srand(seed);
	ls.createBasicRuleSet();

	int tunnelKind = 1;
	std::vector<CaveCarver::StructurePoint> newPoints;
	if (tunnelKind == 0)	// one huge and some smaller
	{
		// Create main cave
		str = ls.runSentence("K", 4);
		cc.createStructurePoints(str, getPosition() + float3(sx * 0.5f, sy * 0.05f, sz * 0.5f), float3(1, 0, 1));

		// Create more caves
		str = ls.runSentence("K", 3);
		cc.createStructurePoints(str, getPosition() + float3(sx * 0.9f, sy * 0.1f, sz * 0.9f), float3(-1, 0, -1));
	}
	else if (tunnelKind == 1) // plenty smaller caves
	{
		int nrOfCaves = 10;
		for (size_t i = 0; i < nrOfCaves; i++)
		{
			str = ls.runSentence("K", 3);
			float3 pos = getPosition() + float3(RandomFloat(0, 1), RandomFloat(0, 0.3f), RandomFloat(0, 1)) * getScale();;
			cc.createStructurePoints(str, pos, float3(RandomFloat(-1.f, 1.f), RandomFloat(-0.1f, 0.1f), RandomFloat(-1.f, 1.f)));
		}
	}

	cc.ajustPointsToTerrain(*this);
	m_structurePoints = cc.getStructurePoints();	// get structure before carve deletes it
	cc.carveData(*this);							// carve resets structure points here so the spawnpoints later won't get scaled the same


	// create spawn points
	std::vector<CaveCarver::StructurePoint> playerSpawnStructurePoints;
	for (size_t i = 0; i < nrOfPlayers; i++)
	{
		// Define the logic of the spawn point
		float3 pos = m_playerSpawnPositions.at(i) * getScale() + getPosition();
		float3 dir = float3(RandomFloat(-1.f, 1.f), RandomFloat(-0.1f, 0.1f), RandomFloat(-1.f, 1.f));
		str = ls.runSentence("K", 2);

		// Creates a all the structure points based on the provided information
		cc.createStructurePoints(str, pos, dir);
		m_playerSpawnPositions.at(i) = pos;
	}

	// Readjust points so they are within the terrain
	cc.ajustPointsToTerrain(*this);
	m_structurePoints.insert(m_structurePoints.end(), cc.getStructurePoints().begin(), cc.getStructurePoints().end());
	playerSpawnStructurePoints.insert(playerSpawnStructurePoints.end(), cc.getStructurePoints().begin(), cc.getStructurePoints().end());
	cc.carveData(*this);

	for (size_t i = 0; i < nrOfPlayers; i++)
	{
		CaveCarver::StructurePoint nearestPoint = playerSpawnStructurePoints.at(0);
		float distance = 999999.0f;
		for (size_t y = 0; y < playerSpawnStructurePoints.size(); y++)
		{
			float currentDistance = DirectX::SimpleMath::Vector3::Distance(m_playerSpawnPositions.at(i), playerSpawnStructurePoints.at(y).pos);
			if (currentDistance < distance)
			{
				distance = currentDistance;
				nearestPoint = playerSpawnStructurePoints.at(y);
			}
		}
		m_playerSpawnPositions.at(i) = nearestPoint.pos;
	}
	Profiler::stop();
}

void MarchingCubeHandler::destroySphere(float3 pos, float radius)
{
	pos = translateWorldToDataSpace(pos);
	int3 dataStride(m_sizeX / s_nrCubes, m_sizeY / s_nrCubes, m_sizeZ / s_nrCubes);

	float voxelLength = getScale().x / m_sizeX;
	radius = radius / voxelLength;

	//raise destruction
	for (int iz = (int)max(0, floorf(pos.z - radius)); iz < (int)min(ceilf(pos.z + radius), m_sizeZ - 1); iz++)
	{
		for (int iy = (int)max(0, floorf(pos.y - radius)); iy < (int)min(ceilf(pos.y + radius), m_sizeY - 1); iy++)
		{
			for (int ix = (int)max(0, floorf(pos.x - radius)); ix < (int)min(ceilf(pos.x + radius), m_sizeX - 1); ix++)
			{
				float length = (pos - float3((float)ix, (float)iy, (float)iz)).Length();
				if (length < radius)
				{
					float falloff = (radius - length * 0.9f) / radius;
					setTerrainPixel(ix, iy, iz, (TERRAINDATATYPE)(m_destroyValue * falloff * 0.5f + m_surfaceValue));
				}
				if (length < radius + 2)
				{
					// Find which marching cubes are affected and add them to the update queue if id isn't aleady there.
					// This find will run unnecessarely often. Should look into alternative methods
					int3 id = int3(ix / dataStride.x, iy / dataStride.y, iz / dataStride.z);
					if (std::find(m_marchingCubeQueue.begin(), m_marchingCubeQueue.end(), id) == m_marchingCubeQueue.end())
						m_marchingCubeQueue.push_back(id);
				}
			}
		}
	}
}

void MarchingCubeHandler::damageSphere(float3 pos, float radius, TERRAINDATATYPE strength)
{
	Profiler::start("damageSphere");
	pos = translateWorldToDataSpace(pos);
	int3 dataStride(m_sizeX / s_nrCubes, m_sizeY / s_nrCubes, m_sizeZ / s_nrCubes);

	float voxelLength = getScale().x / m_sizeX;
	radius = radius / voxelLength;

	//raise destruction
	for (int iz = (int)max(0, floorf(pos.z - radius)); iz < (int)min(ceilf(pos.z + radius), m_sizeZ - 1); iz++)
	{
		for (int iy = (int)max(0, floorf(pos.y - radius)); iy < (int)min(ceilf(pos.y + radius), m_sizeY - 1); iy++)
		{
			for (int ix = (int)max(0, floorf(pos.x - radius)); ix < (int)min(ceilf(pos.x + radius), m_sizeX - 1); ix++)
			{
				float length = (pos - float3((float)ix, (float)iy, (float)iz)).Length();
				if (length < radius)
				{
					float falloff = (radius - length * 0.4f) / radius;
					float v = getTerrainPixel(ix, iy, iz);

					setTerrainPixel(ix, iy, iz, (TERRAINDATATYPE)min(255, v + strength * falloff));
				}
				if (length < radius + 2)
				{
					// Find which marching cubes are affected and add them to the update queue if id isn't aleady there.
					// This find will run unnecessarely often. Should look into alternative methods
					int3 id = int3(ix / dataStride.x, iy / dataStride.y, iz / dataStride.z);
					if (std::find(m_marchingCubeQueue.begin(), m_marchingCubeQueue.end(), id) == m_marchingCubeQueue.end())
						m_marchingCubeQueue.push_back(id);
				}
			}
		}
	}
	Profiler::stop();
}

void MarchingCubeHandler::damageCylinder(float3 pos, float radius, float height, TERRAINDATATYPE strength)
{
	Profiler::start("damageCylinder");
	pos = translateWorldToDataSpace(pos);
	int3 dataStride(m_sizeX / s_nrCubes, m_sizeY / s_nrCubes, m_sizeZ / s_nrCubes);

	float voxelLength = getScale().x / m_sizeX;
	radius = radius / voxelLength;
	height = height / voxelLength;
	//raise destruction
	for (int iz = (int)max(0, floorf(pos.z - radius)); iz < (int)min(ceilf(pos.z + radius), m_sizeZ - 1); iz++)
	{
		for (int iy = (int)max(0, floorf(pos.y - 1)); iy < (int)min(ceilf(pos.y + height + 1), m_sizeY - 1); iy++)
		{
			for (int ix = (int)max(0, floorf(pos.x - radius)); ix < (int)min(ceilf(pos.x + radius), m_sizeX - 1); ix++)
			{
				float length = (pos - float3((float)ix, pos.y, (float)iz)).Length();
				if (length < radius && (pos.y <= iy && iy < pos.y + height + 1))
				{
					float falloff = (radius - length * 0.4f) / radius;
					float v = getTerrainPixel(ix, iy, iz);

					setTerrainPixel(ix, iy, iz, (TERRAINDATATYPE)min(255, v + strength * falloff));
				}
				if (length < radius + 2)
				{
					// Find which marching cubes are affected and add them to the update queue if id isn't aleady there.
					// This find will run unnecessarely often. Should look into alternative methods
					int3 id = int3(ix / dataStride.x, iy / dataStride.y, iz / dataStride.z);
					if (std::find(m_marchingCubeQueue.begin(), m_marchingCubeQueue.end(), id) == m_marchingCubeQueue.end())
						m_marchingCubeQueue.push_back(id);
				}
			}
		}
	}
	Profiler::stop();
}

float MarchingCubeHandler::getTerrainValue(float3 worldPos)
{
	float3 pos = translateWorldToDataSpace(worldPos);
	return getTerrainPixel((int)pos.x, (int)pos.y, (int)pos.z);
}

bool MarchingCubeHandler::isInGround(float3 worldPos)
{
	return getTerrainValue(worldPos) < m_surfaceValue;
}

void MarchingCubeHandler::benchMark()
{
	std::unique_ptr<MarchingCubeHandler> mc;
	int sizes[] = { 64, 128, 256, 512, 1024 };
	int holes[] = { 2, 10, 20 };
	std::string str = "DataType,nrCubes,sizes,GenerateSphere,runAll(ms),runQueued 2 holes,runQueuedSingle 2 holes,runQueued 10 holes,runQueuedSingel 10 holes,runQueued 20 holes,runQueuedSingel 20 holes\n";
	std::string sep = ",";
	LONGLONG time;

	// anonymus functions
	auto add = [&str, &sep](LONGLONG time) {str.append(std::to_string(time) + sep); };

	//auto add = [&str, &tab](int time) {str.append(std::to_string(time) + tab); };
	auto newLine = [&str]()
	{
		str.append("\n");
		std::cout << str;
		str = "";
	};

	for (size_t i = 0; i < 5; i++)
	{
		mc = std::make_unique<MarchingCubeHandler>();
		str.append(TERRAINDATATYPESTR + sep);
		add(s_nrCubes);
		add(sizes[i]);

		// Generate
		Profiler::start("");
		mc->init(sizes[i], sizes[i], sizes[i], 1.f);
		mc->generateData_sphere();
		time = Profiler::stop();
		add(time);

		// Run all
		Profiler::start("");
		mc->runAllMarchingCubes();
		time = Profiler::stop();
		add(time);

		// Run queued
		for (size_t iNrHoles = 0; iNrHoles < 3; iNrHoles++)
		{
			float3 randPos;

			srand(0);
			for (size_t iHole = 0; iHole < holes[iNrHoles]; iHole++)
			{
				randPos = float3(RandomFloat(0, 1), RandomFloat(0, 1), RandomFloat(0, 1));
				mc->damageSphere(randPos, sizes[i] * 0.05f, 20);	// radius is in texel units. Multiply with size to scale
			}
			Profiler::start("");
			mc->runQueuedMarchingCubes();
			add(Profiler::stop());

			srand(0);
			for (size_t iHole = 0; iHole < holes[iNrHoles]; iHole++)
			{
				randPos = float3(RandomFloat(0, 1), RandomFloat(0, 1), RandomFloat(0, 1));
				mc->damageSphere(randPos, sizes[i] * 0.05f, 20);	// radius is in texel units. Multiply with size to scale
			}
			Profiler::start("");
			mc->runQueuedMarchingCubesSingleThread();
			add(Profiler::stop());
		}
		newLine();
	}

	std::cout << str;
}

float MarchingCubeHandler::getTriangleMeshSize()
{
	float size = 0;
	for (int iz = 0; iz < s_nrCubes; iz++)
	{
		for (int iy = 0; iy < s_nrCubes; iy++)
		{
			for (int ix = 0; ix < s_nrCubes; ix++)
			{
				size += m_mcs[ix][iy][iz].getVertexData().size();
			}
		}
	}
	return size * sizeof(float3) * 2;
}

float MarchingCubeHandler::getTerrainDataSize()
{
	return (float)m_totalSize * sizeof(TERRAINDATATYPE);
}

void MarchingCubeHandler::setTriangleMeshes(Physics& physics)
{
	Profiler::start("MarchingCubeHandler::setTriangleMeshes");
	for (int iz = 0; iz < s_nrCubes; iz++)
	{
		for (int iy = 0; iy < s_nrCubes; iy++)
		{
			for (int ix = 0; ix < s_nrCubes; ix++)
			{

				std::vector<float3> vec = m_mcs[ix][iy][iz].getVertexPositions();
				if (vec.size() > 0)
				{
					float3 pos = float3(0, 0, 0);
					pos = pos.Transform(pos, XMMatrixMultiply(m_mcs[ix][iy][iz].getMatrix(), this->getMatrix()));

					m_mcsActor[ix][iy][iz] = physics.generateTriangleMeshCollider(vec, pos, m_mcs[ix][iy][iz].getScale() * this->getScale());
					m_mcsActor[ix][iy][iz]->userData = nullptr;
				}
			}
		}
	}
	Profiler::stop();
}

float MarchingCubeHandler::getScannerCooldown() const
{
	if (m_scannerAnimationTimer < 1.f)
		return -1; // active
	else
		return m_scannerCooldownTimer / m_scannerCooldown; // normalized cooldown
}

MarchingCubeHandler::CubeRayCastInfo MarchingCubeHandler::getRayCastInfo() const
{
	return m_rayInfo;
}
