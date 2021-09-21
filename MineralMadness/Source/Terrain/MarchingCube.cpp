#include "pch.h"
#include "MarchingCube.h"
#include "MarchingCubeData.h"
#include "Graphics.h"

// init statics 
int MarchingCube::s_nrCubes = 10;
std::shared_ptr<float[]> MarchingCube::s_terrainData = nullptr;	

//void MarchingCube::initDataTexture(int sizeX, int sizeY, int sizeZ)
//{
//	m_sizeX = sizeX;
//	m_sizeY = sizeY;
//	m_sizeZ = sizeZ;
//	m_totalSize = m_sizeX * m_sizeY * m_sizeZ;
//
//	std::shared_ptr<float[]> sp(new float[m_totalSize]);
//	m_terrainData.swap(sp);
//}

//void MarchingCube::setTerrainPixel(int x, int y, int z, float value)
//{
//	int index = x + y * m_sizeX + z * m_sizeX * m_sizeY;
//	if (0 <= index && index < m_totalSize)
//		m_terrainData[index] = value;
//
//}

float MarchingCube::getTerrainPixel(int x, int y, int z) const
{
	int3 totalSizes(m_sizeX * s_nrCubes, m_sizeY * s_nrCubes, m_sizeZ * s_nrCubes);
	int totalTotal = totalSizes.x * totalSizes.y * totalSizes.z;

	int index = (x + m_startDataPos.x) + (y + m_startDataPos.y) * totalSizes.x +
		(z + m_startDataPos.z) * totalSizes.x * totalSizes.y;
	//int index = x + y * m_sizeX + z * m_sizeX * m_sizeY;

	if (0 <= index && index < totalTotal)
		return s_terrainData[index];
	else
		return 100;
}

//
//float MarchingCube::sampleTerrain(float x, float y, float z) const
//{
//	float returnValue = 0;
//	return returnValue;
//}


// Not sure if works since hanlder update. maybe
float3 MarchingCube::translateWorldToDataSpace(float3 pos) 
{
	// translate worldPos to terrainData's local position. (Assumes terrain is not rotated)	
	float4x4 invWorldMat = getMatrix().Invert();

	// worldSpace [-inf, inf] to localSpace [0, 1]
	float3::Transform(pos, invWorldMat);
	float3 scale = getScale();

	// localSpace to dataSpace [0, m_sizeX/Y/Z]
	float3 dataSizes((float)m_sizeX, (float)m_sizeY, (float)m_sizeZ);
	pos *= dataSizes;
	return pos;
}

void MarchingCube::singleMarchCube(int x, int y, int z)
{
	float4 cubeCorners[8];	// corner with position in xyz and density value in w.
	float tx, ty, tz;			// temp position coordinates
	float3 cubeLengths = float3(1 / (float)m_sizeX, 1 / (float)m_sizeY, 1 / (float)m_sizeZ);

	for (size_t i = 0; i < 8; i++)
	{
		tx = x + MarchingCubeData::vertexOffset[i][0];
		ty = y + MarchingCubeData::vertexOffset[i][1];
		tz = z + MarchingCubeData::vertexOffset[i][2];
		float value = getTerrainPixel((int)tx, (int)ty, (int)tz);

		// Positions are scaled to make the whole marching cube unit length.
		cubeCorners[i] = DirectX::SimpleMath::Vector4(tx * cubeLengths.x, ty * cubeLengths.y, tz * cubeLengths.z, value);
	}

	// create index flag that identifies which corners are "inside" the surface
	int cubeIndex = 0;
	if (cubeCorners[0].w < m_surfaceValue) { cubeIndex |= 1 << 0; }
	if (cubeCorners[1].w < m_surfaceValue) { cubeIndex |= 1 << 1; }
	if (cubeCorners[2].w < m_surfaceValue) { cubeIndex |= 1 << 2; }
	if (cubeCorners[3].w < m_surfaceValue) { cubeIndex |= 1 << 3; }
	if (cubeCorners[4].w < m_surfaceValue) { cubeIndex |= 1 << 4; }
	if (cubeCorners[5].w < m_surfaceValue) { cubeIndex |= 1 << 5; }
	if (cubeCorners[6].w < m_surfaceValue) { cubeIndex |= 1 << 6; }
	if (cubeCorners[7].w < m_surfaceValue) { cubeIndex |= 1 << 7; }

	// Create the triangels. 
	// triangleConnectionTable holds which edge points should be connected 
	// to create triangles, index is -1 if there is no more triangles in cube. 
	for (size_t i = 0; MarchingCubeData::triangleConnectionTable[cubeIndex][i] != -1; i += 3)
	{
		// Find 
		int edgeIndex = MarchingCubeData::triangleConnectionTable[cubeIndex][i];
		int a0 = MarchingCubeData::edgeConnection[edgeIndex][0];
		int b0 = MarchingCubeData::edgeConnection[edgeIndex][1];

		edgeIndex = MarchingCubeData::triangleConnectionTable[cubeIndex][i + 1];
		int a1 = MarchingCubeData::edgeConnection[edgeIndex][0];
		int b1 = MarchingCubeData::edgeConnection[edgeIndex][1];

		edgeIndex = MarchingCubeData::triangleConnectionTable[cubeIndex][i + 2];
		int a2 = MarchingCubeData::edgeConnection[edgeIndex][0];
		int b2 = MarchingCubeData::edgeConnection[edgeIndex][1];

		float3 tri[3];
		tri[0] = MarchingCubeData::pointLerp(cubeCorners[a1], cubeCorners[b1], m_surfaceValue);
		tri[1] = MarchingCubeData::pointLerp(cubeCorners[a0], cubeCorners[b0], m_surfaceValue);
		tri[2] = MarchingCubeData::pointLerp(cubeCorners[a2], cubeCorners[b2], m_surfaceValue);

		DirectX::SimpleMath::Vector3 norm;
		norm = MarchingCubeData::getNormal(tri[0], tri[1], tri[2]);
		VertexData vertexData;

		for (int ip = 0; ip < 3; ip++)
		{
			vertexData.position = tri[ip];
			vertexData.normal = norm;

			m_vertexBuffer.push_back(vertexData);
		}
	}
}

void MarchingCube::fillPipelineInstances()
{
	m_pipelineInstances.resize(1);
	std::shared_ptr<PipelineInstance> instance = std::make_shared<PipelineInstance>(PipelineStateIdentifier::State_MarchingCubes);
	instance->setVertexBuffer(0, m_vertexBuffer);
	
	instance->setConstantBuffer(0, getMatrixBuffer(), PipelineStage::Stage_Vertex);
	instance->setVertexDrawCall((UINT)m_vertexBuffer.size());
	m_pipelineInstances[0] = instance;
}

void MarchingCube::_draw(const float4x4& matrix)
{
	//runMarchingCubes(); // only runs if data has changed

	updateMatrixBuffer(matrix);
	for (size_t i = 0; i < m_pipelineInstances.size(); i++)
	{
		Graphics::getInstance()->pushPipelineInstance_Opaque(m_pipelineInstances[i]);
	}
}

void MarchingCube::_drawShadow(const float4x4& matrix)
{
}

MarchingCube::MarchingCube()
{
	m_sizeX = 0;
	m_sizeY = 0;
	m_sizeZ = 0;
	m_surfaceValue = 0.f;
	m_destroyValue = 10.f;

	m_dataHasChanged = false;
}

MarchingCube::~MarchingCube()
{
}

//void MarchingCube::generateData_sphere(int sizeX, int sizeY, int sizeZ)
//{
//	initDataTexture(sizeX, sizeY, sizeZ);
//
//	float boundSize = 10;
//	float planetRadius = 4;
//	float3 id;
//	float3 dataSizeMinusOne((float)sizeX - 1, (float)sizeY - 1, (float)sizeZ - 1);
//
//	for (int iz = 0; iz < sizeZ; iz++)
//	{
//		id.z = (float)iz;
//		for (int iy = 0; iy < sizeY; iy++)
//		{
//			id.y = (float)iy;
//			for (int ix = 0; ix < sizeX; ix++)
//			{
//				id.x = (float)ix;
//
//				// Sphere
//				float3 worldPos = ((id / dataSizeMinusOne) - float3(0.5, 0.5, 0.5)) * boundSize;
//				float distFromCentre = worldPos.Length();
//				float mapValue = distFromCentre - planetRadius;
//				setTerrainPixel(ix, iy, iz, mapValue);
//
//			}
//		}
//	}
//	m_dataHasChanged = true;
//}

/* Simple placeholder data generation function.
	Creates a cheese. */
	//void MarchingCube::generateData_cheese(int sizeX, int sizeY, int sizeZ)
	//{
	//	initDataTexture(sizeX, sizeY, sizeZ);
	//
	//	for (float iz = 0; iz < sizeZ; iz++)
	//	{
	//		for (float iy = 0; iy < sizeY; iy++)
	//		{
	//			for (float ix = 0; ix < sizeX; ix++)
	//			{
	//				float radius = (sizeX + sizeZ) / 2.f;
	//				float angle = 3 / 3.5f;
	//				float2 pos(ix, iz);
	//				float2 posNorm(pos);
	//				posNorm.Normalize();
	//				float2 one(1, 1);
	//				one.Normalize();
	//
	//				if (pos.Length() < radius && posNorm.Dot(one) > angle)
	//					setTerrainPixel((int)roundf(ix), (int)roundf(iy), (int)roundf(iz), -10);
	//				else
	//					setTerrainPixel((int)roundf(ix), (int)roundf(iy), (int)roundf(iz), 10);
	//
	//				if (iy == 0 || (sizeY * 0.6) < iy)
	//					setTerrainPixel((int)roundf(ix), (int)roundf(iy), (int)roundf(iz), 10);
	//			}
	//		}
	//	}
	//
	//	//Create cheese holes
	//	for (size_t i = 0; i < 100; i++)
	//	{
	//		float x = RandomFloat(0.0f, 1.0f);
	//		float y = RandomFloat(0.0f, 1.0f);
	//		float z = RandomFloat(0.0f, 1.0f);
	//		float strength = RandomFloat(m_sizeX * 0.01f, m_sizeX * 0.07f);;
	//		destroySphere(float3(x, y, z), strength, false);
	//	}
	//
	//	m_dataHasChanged = true;
	//}

	//void MarchingCube::setTerrainData(int sizeX, int sizeY, int sizeZ, float arr[])
	//{
	//	m_sizeX = sizeX;
	//	m_sizeY = sizeY;
	//	m_sizeZ = sizeZ;
	//	m_totalSize = m_sizeX * m_sizeY * m_sizeZ;
	//
	//	std::shared_ptr<float[]> sp(arr);
	//	m_terrainData.swap(sp);
	//}
	//
	//void MarchingCube::setTerrainData(int sizeX, int sizeY, int sizeZ, std::shared_ptr<float[]> sp)
	//{
	//	m_sizeX = sizeX;
	//	m_sizeY = sizeY;
	//	m_sizeZ = sizeZ;
	//	m_totalSize = m_sizeX * m_sizeY * m_sizeZ;
	//	m_terrainData = sp;
	//}

void MarchingCube::runMarchingCubes()
{
	//if (!m_dataHasChanged)
	//	return;


	m_vertexBuffer.clear();		// empty buffer so things can disapear when destroyed

	for (int iz = 0; iz < m_sizeX; iz++)
	{
		for (int iy = 0; iy < m_sizeY; iy++)
		{
			for (int ix = 0; ix < m_sizeZ; ix++)
			{
				singleMarchCube(ix, iy, iz);
			}
		}
	}

	// Set origin of mesh to center. Not fully done, will mess with translating posititons to data
	//bool setOriginAtCenter = false;	// 
	//if (setOriginAtCenter)
	//{
	//	for (size_t i = 0; i < m_vertexBuffer.size(); i++)
	//	{
	//		m_vertexBuffer[i].position.x -= 0.5f;
	//		m_vertexBuffer[i].position.y -= 0.5f;
	//		m_vertexBuffer[i].position.z -= 0.5f;
	//	}
	//}



	m_vertexBuffer.updateBuffer();
	fillPipelineInstances();

	m_dataHasChanged = false;
}


//void MarchingCube::destroySphere(float3 pos, float radius, bool updateMesh)
//{
//	pos = translateWorldToDataSpace(pos);
//
//	//raise destruction
//	for (int iz = (int)max(0, roundf(pos.z - radius)); iz < (int)min(roundf(pos.z + radius), m_sizeZ - 1); iz++)
//	{
//		for (int iy = (int)max(0, roundf(pos.y - radius)); iy < (int)min(roundf(pos.y + radius), m_sizeY - 1); iy++)
//		{
//			for (int ix = (int)max(0, roundf(pos.x - radius)); ix < (int)min(roundf(pos.x + radius), m_sizeX - 1); ix++)
//			{
//				//if (pos.x - ix < radius3.x && pos.y - iy < radius3.y && pos.z - iz < radius3.z)
//				if ((pos - float3((float)ix, (float)iy, (float)iz)).Length() < radius)
//				{
//					setTerrainPixel(ix, iy, iz, m_destroyValue);
//				}
//			}
//		}
//	}
//
//	m_dataHasChanged = true;
//
//	// update terrain
//	if (updateMesh)
//		runMarchingCubes();
//}
//
//float MarchingCube::getTerrainValue(float3 worldPos)
//{
//	float3 pos = translateWorldToDataSpace(worldPos);
//	return getTerrainPixel((int)pos.x, (int)pos.y, (int)pos.z);
//}
//
//bool MarchingCube::isInGround(float3 worldPos)
//{
//	return getTerrainValue(worldPos) < m_surfaceValue;
//}

void MarchingCube::setStartDataPos(int3 pos)
{
	m_startDataPos = pos;
}

void MarchingCube::setTerrainData(std::shared_ptr<float[]> data)
{
	s_terrainData = data;
}

void MarchingCube::setNrCubes(int nr)
{
	s_nrCubes = nr;
}

void MarchingCube::setDataSizes(int x, int y, int z)
{
	m_sizeX = x;
	m_sizeY = y;
	m_sizeZ = z;
}

void MarchingCube::setDataSizes(int3 sizes)
{
	m_sizeX = sizes.x;
	m_sizeY = sizes.y;
	m_sizeZ = sizes.z;
}

DirectX::BoundingBox MarchingCube::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}
