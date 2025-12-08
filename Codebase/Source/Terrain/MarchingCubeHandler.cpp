#include "pch.h"
#include "Graphics.h"
#include "MarchingCubeHandler.h"
#include "Profiler.h"
#include "ThreadPool.h"
#include "L_System.h"
#include "CaveCarver.h"
#include "Physics.h"
#include "Scene.h"
#include "Controls.h"
#include "AudioController.h"
#include "DetonableSticky.h"
#include "Rocket.h"
#include "MagneticBomb.h"
#include "EnemyPlayer.h"
#include "BotPlayer.h"
#include "DepositStation.h"
#include "Mineral.h"
#include <span>
#include <numeric>
#include <ranges>

void MarchingCubeHandler::initDataTexture(int sizeX, int sizeY, int sizeZ)
{
	// Round down to multiple of the amount of MarchingCubes. Don't want to handle exception cases at ends right now
	m_sizeX = sizeX - (sizeX % s_nrCubes);
	m_sizeY = sizeY - (sizeY % s_nrCubes);
	m_sizeZ = sizeZ - (sizeZ % s_nrCubes);
	m_totalSize = m_sizeX * m_sizeY * m_sizeZ;

	std::shared_ptr<MCVoxel[]> sp(new MCVoxel[m_totalSize]);
	m_terrainData.swap(sp);

	float longest = (float)max(max(m_sizeX, m_sizeY), m_sizeZ);
	rescale(float3(m_sizeX / longest, m_sizeY / longest, m_sizeZ / longest));
}

void MarchingCubeHandler::setTerrainPixel(int x, int y, int z, MCVoxel value)
{
	int index = x + y * m_sizeX + z * m_sizeX * m_sizeY;
	if (0 <= index && index < m_totalSize) {
		m_terrainData[index] = value;
	}
}

MCVoxel MarchingCubeHandler::getTerrainPixel(int x, int y, int z) const
{
	int index = x + y * m_sizeX + z * m_sizeX * m_sizeY;
	if (0 <= index && index < m_totalSize)
		return m_terrainData[index];
	else
		return MCVoxel::Empty;
}

MCVoxel MarchingCubeHandler::getTerrainPixel(float3 pos) const
{
	int3 nodeIndex(pos.x, pos.y, pos.z);
	float3 frac(pos.x - nodeIndex.x, pos.y - nodeIndex.y, pos.z - nodeIndex.z);
	MCVoxel edgeValue[2][2][2];
	for (int ix = 0; ix < 2; ix++)
		for (int iy = 0; iy < 2; iy++)
			for (int iz = 0; iz < 2; iz++)
				edgeValue[ix][iy][iz] = getTerrainPixel(nodeIndex.x + ix, nodeIndex.y + iy, nodeIndex.z + iz);

	// bottom plane
	MCVoxel botx0 = MCVoxel::Blend(edgeValue[0][0][0], edgeValue[1][0][0], frac.x);
	MCVoxel botx1 = MCVoxel::Blend(edgeValue[0][0][1], edgeValue[1][0][1], frac.x);
	MCVoxel botz = MCVoxel::Blend(botx0, botx1, frac.z);
	// top plane
	MCVoxel topx0 = MCVoxel::Blend(edgeValue[0][1][0], edgeValue[1][1][0], frac.x);
	MCVoxel topx1 = MCVoxel::Blend(edgeValue[0][1][1], edgeValue[1][1][1], frac.x);
	MCVoxel topz = MCVoxel::Blend(topx0, topx1, frac.z);
	// center
	MCVoxel midy = MCVoxel::Blend(botz, topz, frac.y);
	return midy;
}

float MarchingCubeHandler::translateWorldLengthToDataSpace(float worldLength) const
{
	const float voxelLength = getScale().x / m_sizeX;
	return worldLength / voxelLength;
}

float3 MarchingCubeHandler::translateWorldToDataSpace(float3 worldPos) const
{
	float3 pos = translateWorldToLocalSpace(worldPos);
	// localSpace to dataSpace [0, m_sizeX/Y/Z]
	float3 dataSizes((float)m_sizeX, (float)m_sizeY, (float)m_sizeZ);
	pos *= dataSizes;
	return pos;
}

float3 MarchingCubeHandler::translateWorldToLocalSpace(float3 worldPos) const
{
	// translate worldPos to MarchingCubeHandler's local position. 
	// worldSpace [-inf, inf] to localSpace [0, 1]
	float4x4 invWorldMat = (getScalingMatrix() * getRotationMatrix() * getTranslateMatrix()).Invert();
	return float3::Transform(worldPos, invWorldMat);
}

bool MarchingCubeHandler::queueMarchingCube(int3 cubeIdx)
{
	if (cubeIdx.x >= 0 && cubeIdx.x < s_nrCubes &&
		cubeIdx.y >= 0 && cubeIdx.y < s_nrCubes &&
		cubeIdx.z >= 0 && cubeIdx.z < s_nrCubes) {
		const int linearIdx = cubeIdx.x + cubeIdx.y * s_nrCubes + cubeIdx.z * s_nrCubes * s_nrCubes;
		if (linearIdx < 0 && linearIdx >= m_marchingCubeQueueLookup.size())
			return false; // idx outside valid value
		if (!m_marchingCubeQueueLookup[linearIdx]) {
			m_marchingCubeQueueLookup[linearIdx] = true;
			m_marchingCubeQueue.push_back(cubeIdx);
			return true;
		}
	}
	return false;
}

bool MarchingCubeHandler::queueMarchingCube_pixelIndex(int3 pixelIdx)
{
	const int3 dataStride(m_sizeX / s_nrCubes, m_sizeY / s_nrCubes, m_sizeZ / s_nrCubes);
	int3 cubeIdx = pixelIdx / dataStride;
	int3 restIdx = int3(pixelIdx.x % dataStride.x, pixelIdx.y % dataStride.y, pixelIdx.z % dataStride.z);
	// add to queue
	bool addedAnyCubeToQueue = queueMarchingCube(cubeIdx);
	// check if adjacent
	bool isAtEdge = (restIdx.x == 0 || restIdx.y == 0 || restIdx.z == 0 ||
		restIdx.x == dataStride.x - 1 || restIdx.y == dataStride.y - 1 || restIdx.z == dataStride.z - 1);
	if (isAtEdge) {
		// add adjacent cubes
		for (int ix = 0; ix < 3; ix++)
		{
			for (int iy = 0; iy < 3; iy++)
			{
				for (int iz = 0; iz < 3; iz++)
				{
					int3 sampleIdx = int3(pixelIdx.x + ix - 1, pixelIdx.y + iy - 1, pixelIdx.z + iz - 1);
					int3 cubeIdx = sampleIdx / dataStride;
					addedAnyCubeToQueue |= queueMarchingCube(cubeIdx);
				}
			}
		}
	}

	return addedAnyCubeToQueue;
}

void MarchingCubeHandler::_draw(const float4x4& matrix)
{
	// fetch frustum planes
	Camera& camera = Graphics::getInstance()->getActiveCamera();
	FrustumPlanes fp(camera.getBoundingFrustum());
	// transform to local space
	fp.Transform(getMatrix().Invert()); // transform frustum planes to local space
	// cull octree
	std::vector<OctreeItem*> cubes;
	Profiler::start("MC Culling");
	m_octree->cullElements(fp, cubes);
	Profiler::stop();
	// draw chunks
	bool scannerActive = (m_scanningState != Scan_Inactive);
	Profiler::start("MC Draw");
	for (const auto& cube : cubes)
	{
		cube->mcPtr->setScannerState(scannerActive);
		cube->mcPtr->draw(matrix);
	}
	Profiler::stop();

	// draw shadow
	std::shared_ptr<DrawableOctree<DrawableObject*>>* request = (std::shared_ptr<DrawableOctree<DrawableObject*>>*) & m_octree;
	request->get()->m_matrix_renderingOrientation = matrix;
	Graphics::getInstance()->pushDrawableOctree(*request);

	// draw decor
	for (const auto& cube : cubes)
	{
		for (const auto& decor : cube->decorRefs)
		{
			DecorCollection& collection = m_decor[decor.decorCollIdx];
			DecorCollection::DecorInstance& instance = collection.m_instances[decor.decorInstIdx];
			if (!instance.drawed && instance.visibility) {
				instance.drawed = true;
				Graphics::getInstance()->debugDraw_model(collection.m_name, instance.matrix, instance.color);
			}
		}
	}
	// reset drawed state
	for (size_t iCol = 0; iCol < m_decor.size(); iCol++)
	{
		for (size_t iInst = 0; iInst < m_decor[iCol].m_instances.size(); iInst++)
		{
			m_decor[iCol].m_instances[iInst].drawed = false;
		}
	}

	//float3 cellSize = float3(1.f) / float3(m_sizeX, m_sizeY, m_sizeZ);
	//float3 localPlayerPos = float3::Transform(getScene()->m_player.getPosition(), matrix.Invert());
	//size_t count = 0;
	//for (size_t ix = 0; ix < m_sizeX; ix++)
	//{
	//	for (size_t iy = 0; iy < m_sizeY; iy++)
	//	{
	//		for (size_t iz = 0; iz < m_sizeZ; iz++)
	//		{
	//			Transformation transform;
	//			transform.setPosition(float3((float)ix, (float)iy, (float)iz) * cellSize);
	//			transform.setScale(0.001f);
	//			if ((transform.getPosition() - localPlayerPos).Length() < 0.1f) {
	//				Graphics::getInstance()->debugDraw_model("sphere.fbx", transform.getMatrix() * matrix, (getTerrainPixel(ix, iy, iz) < m_surfaceValue ? float3(1, 0, 0) : float3(0, 1, 0)));
	//				count++;
	//			}
	//		}
	//	}
	//}
	//ErrorLogger::log("Cells: " + std::to_string(count) + "/" + std::to_string(m_sizeX * m_sizeY * m_sizeZ));
}

void MarchingCubeHandler::onInternalMessage(int type, DataStream& message)
{
	NetworkMessage msgType = (NetworkMessage)type;
	switch (msgType)
	{
	case MarchingCubeHandler::SphereDestruction:
		float3 worldPosition;
		float worldRadius;
		float smoothingDataRange;
		message >> worldPosition >> worldRadius >> smoothingDataRange;
		damageSphere(worldPosition, worldRadius, smoothingDataRange);
		break;
	}
}

MarchingCubeHandler::MarchingCubeHandler() :
	GameObject(Identifier::GetClassID<MarchingCubeHandler>(), PhysicsType::None),
	m_cbuffer_scannerProperties(Graphics::getInstance()->getScanningPropertiesBuffer())
{
	if (Network::getInstance()->getGameConnectionType() == GameConnectionType::Host)
		NetworkObjectIdentifier::setHost(NetworkObjectStaticId::MarchingCube);
	else
		NetworkObjectIdentifier::setClient(NetworkObjectStaticId::MarchingCube);

	ObjectNode::setNodeName("MarchingCube");

	m_sizeX = 0;
	m_sizeY = 0;
	m_sizeZ = 0;
	m_totalSize = 0;

	m_surfaceValue = 129.f;
	m_destroyValue = 0.f;

	m_sound_scanning.setSound("scanning");

	attach<MossQualityChangedEvent>();
}

MarchingCubeHandler::~MarchingCubeHandler()
{

}

void MarchingCubeHandler::imgui_edit()
{
	if (ImGui::BeginTabBar("TabBar")) {
		if (ImGui::BeginTabItem("Transform")) {
			ObjectNode::imgui_properties();
			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem("Cubes")) {
			ImGui::InputInt("Seed", &editInfo.seed);
			ImGui::SameLine();
			if (ImGui::Button("Random"))
				editInfo.seed = rand();
			ImGui::InputInt("Size", &editInfo.size);
			ImGui::InputFloat("Scale", &editInfo.scale);
			if (ImGui::Button("Init")) {
				init(editInfo.size, editInfo.size, editInfo.size, editInfo.scale);
			}
			ImGui::SameLine();
			if (ImGui::Button("Generate")) {
				generateData_testCave(2, editInfo.seed);
				runAllMarchingCubes();
			}
			ImGui::EndTabItem();
		}
		ImGui::EndTabBar();
	}
}

void MarchingCubeHandler::onEvent(const Event* e)
{
	EventID id = e->getID();
	// This event should only be sent out whenever a change has been made
	if (MossQualityChangedEvent::getEventID() == id)
	{
		const MossQualityChangedEvent* v = static_cast<const MossQualityChangedEvent*>(e);
		setMossQuality(v->mossQuality);
	}
}

void MarchingCubeHandler::init(int sizeX, int sizeY, int sizeZ, float scale)
{
	setScale(float3(1.f) * scale);
	initDataTexture(sizeX, sizeY, sizeZ);
	m_cbuffer_terrainColor.init();
	initTerrainColorData();

	setMossQuality(Graphics::getInstance()->getMossQuality());
	initCubes();
	initOctree();
}

void MarchingCubeHandler::initTerrainColorData()
{
	m_cbuffer_terrainColor.mapHeight = getScale().y;
	m_cbuffer_terrainColor.coloringSetting = 2; // temp? 7  for greener

	std::ranges::fill(std::span(m_cbuffer_terrainColor.diggHoles), float4{ 0.f });
	m_cbuffer_terrainColor.updateBuffer();
}

void MarchingCubeHandler::_update(float dt)
{
	if (!isLinked())
		return;

	// DEBUG voronoi terrain coloring
	//if (ImGui::Begin("Voronoi Coloring")) {
	//	ImGui::InputInt("NrOfPalettePoints", &m_voronoiColoringParams.nrOfPalettePoints);
	//	ImGui::InputInt("NrOfVoronoiPoints", &m_voronoiColoringParams.nrOfVoronoiPoints);
	//	ImGui::InputFloat("PaletteBlurExponent", &m_voronoiColoringParams.paletteBlurExponent);
	//	if (ImGui::Button("Update"))
	//		updateVoronoiColoring();
	//}
	//ImGui::End();

	static bool changed = true;

#if DEV_MODE
	// TerrainColor properties
	/*if (ImGui::Begin("Terrrain color properties"))
	{
		if (ImGui::SliderFloat("dot value floor", &m_terrainColorData.colorLimits.x, -1, 1))
			changed = true;
		if (ImGui::SliderFloat("dot value ceiling", &m_terrainColorData.colorLimits.y, -1, 1))
			changed = true;
		if (ImGui::ColorEdit3("Color Floor", (float*)&m_terrainColorData.colorFloor))
			changed = true;
		if (ImGui::ColorEdit3("Color Walls", (float*)&m_terrainColorData.colorWall))
			changed = true;
		if (ImGui::ColorEdit3("Color Ceiling", (float*)&m_terrainColorData.colorCeil))
			changed = true;
	}
	ImGui::End();*/
#endif

	//if (changed)
	//{
	//	changed = false;
	//	m_cbuffer_terrainColor.set(m_terrainColorData);
	//	m_cbuffer_terrainColor.updateBuffer();

	//	for (size_t x = 0; x < s_nrCubes; x++)
	//	{
	//		for (size_t y = 0; y < s_nrCubes; y++)
	//		{
	//			for (size_t z = 0; z < s_nrCubes; z++)
	//			{
	//				m_mcs[x][y][z].bindColorBuffer(m_cbuffer_terrainColor);
	//			}
	//		}
	//	}
	//}

	switch (m_scanningState)
	{
	case MarchingCubeHandler::Scan_Inactive:
		m_scannerCooldown = Clamp<float>(m_scannerCooldown - dt, 0, m_scannerMaxCooldown);
		if (Controls::controlDown(Controls::ControlFunction::SCANNER) && !m_waitForCooldown && IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE)
		{
			m_scanningState = Scan_Active;
			// On Activation
			m_cbuffer_scannerProperties.transparency = 1;
			m_scannerAnimationTimer = 0;
			m_scannerActivationTimer = 0;
			// Play sound
			m_sound_scanning.play();
		}
		break;
	case MarchingCubeHandler::Scan_Active:
		if (!m_scannerUnlimitedCooldown)
			m_scannerCooldown = Clamp<float>(m_scannerCooldown + dt, 0, m_scannerMaxCooldown);
		m_scannerActivationTimer = Clamp<float>(m_scannerActivationTimer + dt, 0, m_scannerMinimumActivationTime);
		if ((!Controls::controlDown(Controls::ControlFunction::SCANNER) && m_scannerActivationTimer == m_scannerMinimumActivationTime) || m_waitForCooldown)
		{
			m_scanningState = Scan_Fade;
			// On Fade
			m_scannerAlphaTimer = m_scannerAlphaFadeTime;

			// Get depositstations for ping sounds
			const std::vector<std::shared_ptr<DepositStation>>& m_depositStations = *getScene()->getGameObjects<DepositStation>();
			for (size_t i = 0; i < m_depositStations.size(); i++)
			{
				if (m_depositStations[i]->getActive())
				{
					m_depositStationsPos.push_back(m_depositStations[i]->getPosition());
				}
			}

		}
		break;
	case MarchingCubeHandler::Scan_Fade:

		m_depositPingTimer.update();
		if (m_depositPingTimer.getTimePassed() >= m_depositPingInterval)
		{
			m_depositPingTimer.reset();

			float3 playerPosition = getScene()->getPlayer().getPosition();
			float minLength = FLT_MAX;
			int closestStationIndex = -1;
			for (int i = 0; i < m_depositStationsPos.size(); i++)
			{
				float curLength = (m_depositStationsPos[i] - playerPosition).Length();
				if (curLength < minLength)
				{
					closestStationIndex = i;
					minLength = curLength;
				}
			}

			if (closestStationIndex >= 0)
			{
				Sound depositPing;
				depositPing.setSound("deposit_ping");
				depositPing.setEffects(false);
				depositPing.setPosition(m_depositStationsPos[closestStationIndex]);
				depositPing.play();
				m_depositStationsPos.erase(m_depositStationsPos.begin() + closestStationIndex);
			}
		}

		m_scannerCooldown = Clamp<float>(m_scannerCooldown - dt, 0, m_scannerMaxCooldown);
		if (m_scannerAlphaTimer == 0)
		{
			m_scanningState = Scan_Inactive;
			// On Inactive
			m_scannerAnimationTimer = 0;

			m_depositPingTimer.reset();
			m_depositStationsPos.clear();
		}
		break;
	}
	if (!m_waitForCooldown && m_scannerCooldown == m_scannerMaxCooldown) // on begin cooldown
	{
		m_waitForCooldown = true;
	}
	if (m_waitForCooldown && m_scannerCooldown == 0) // on end cooldown
	{
		m_waitForCooldown = false;
	}

	if (m_scanningState == Scan_Active || m_scanningState == Scan_Fade)
	{
		// Scanner Animation
		m_scannerAnimationTimer = Clamp<float>(m_scannerAnimationTimer + dt / m_scannerAnimationLength, 0, 1); // update timer
		float scanAnimation = 1 - pow(1 - sin(m_scannerAnimationTimer * DirectX::XM_PI / 2.f), m_scannerAnimationPower);
		m_cbuffer_scannerProperties.radiusMid = scanAnimation * m_scannerMaxDistance;
		m_cbuffer_scannerProperties.radiusMax = m_cbuffer_scannerProperties.radiusMid + m_scannerForwardFalloffDistance;
		m_cbuffer_scannerProperties.radiusMin = 0;
	}
	if (m_scanningState == Scan_Fade)
	{
		m_scannerAlphaTimer = max(m_scannerAlphaTimer - dt, 0);
		float alpha = m_scannerAlphaTimer / m_scannerAlphaFadeTime;
		alpha = Clamp<float>(alpha, 0, 1);
		m_cbuffer_scannerProperties.transparency = alpha;
	}
	m_cbuffer_scannerProperties.timer += dt;

	updateMoss(dt);
	m_cbuffer_terrainColor.updateBuffer();
}

void MarchingCubeHandler::read_sceneNode_internal(std::ifstream& file)
{
	int sizeX, sizeY, sizeZ;
	fileRead(file, sizeX);
	fileRead(file, sizeY);
	fileRead(file, sizeZ);
	float scale = fileRead<float>(file);
	unsigned int seed = fileRead<unsigned int>(file);

	if (sizeX > 0 && sizeY > 0 && sizeZ > 0) {
		init(sizeX, sizeY, sizeZ, scale);
		generateData_testCave(2, seed);
		runAllMarchingCubes();
	}

	editInfo.size = sizeX;
	editInfo.scale = scale;
	editInfo.seed = seed;
}

void MarchingCubeHandler::write_sceneNode_internal(std::ofstream& file)
{
	fileWrite(file, m_sizeX);
	fileWrite(file, m_sizeY);
	fileWrite(file, m_sizeZ);
	fileWrite(file, getScale().x);
	fileWrite(file, m_latestSeed);
}

float3 MarchingCubeHandler::translateDataToWorldSpace(int3 dataIdx) const
{
	float3 dataSizes((float)m_sizeX, (float)m_sizeY, (float)m_sizeZ);
	float3 localSpace = float3((float)dataIdx.x, (float)dataIdx.y, (float)dataIdx.z) / dataSizes;
	float3 worldSpace = translateLocalToWorldSpace(localSpace);
	return worldSpace;
}

float3 MarchingCubeHandler::translateLocalToWorldSpace(float3 localPos) const
{
	float4x4 worldMat = (getScalingMatrix() * getRotationMatrix() * getTranslateMatrix());
	return float3::Transform(localPos, worldMat);
}

float easeInCubic(float x)
{
	return x * x;
}

void MarchingCubeHandler::eraseDecor_sphere(float3 worldPos, float radius)
{
	float3 localPos = translateWorldToLocalSpace(worldPos);
	float localRadius = radius / getScale().x;
	std::vector<OctreeItem*> cubes;
	m_octree->cullElements(DirectX::BoundingBox(localPos, float3(localRadius)), cubes);

	float radiusSquared = radius * radius;
	for (size_t iCubes = 0; iCubes < cubes.size(); iCubes++)
	{
		std::vector<OctreeItem::DecorRef>& refs = cubes[iCubes]->decorRefs;
		for (size_t iRef = 0; iRef < refs.size(); iRef++)
		{
			OctreeItem::DecorRef& ref = refs[iRef];
			DecorCollection& collection = m_decor[ref.decorCollIdx];
			DecorCollection::DecorInstance& instance = collection.m_instances[ref.decorInstIdx];
			float3 instanceWPos = float3::Transform(float3::Zero, instance.matrix);
			if ((instanceWPos - worldPos).LengthSquared() < radiusSquared) {
				// set to invisible
				instance.visibility = false;
				// remove ref (might exist in other cube as ref)
				refs.erase(refs.begin() + iRef);
				iRef--;
			}
		}
	}
}

void MarchingCubeHandler::addDiggHole(float3 worldPos, float radius)
{
	radius += m_diggHoleRadiusModifier;
	float4 newHole = float4(worldPos.x, worldPos.y, worldPos.z, radius);

	// Searching the insertion point
	auto greaterRadius = [](const float4& a, const float4& b) {return a.w > b.w; };
	auto const insertion_point =
		std::upper_bound(m_diggHoles.begin(), m_diggHoles.end(), newHole, greaterRadius);
	m_diggHoles.insert(insertion_point, newHole);
}


void MarchingCubeHandler::updateMossDisplacements()
{
	constexpr int reserved = 20;
	std::vector<float4> places;
	places.reserve(reserved);

	float3 player = getScene()->getPlayer().getPosition();
	places.push_back(float4(player.x, player.y - 0.2f, player.z, 0.35f));

	for (auto& item : *getScene()->getGameObjects<EnemyPlayer>())
		places.push_back(float4(item->getPosition().x, item->getPosition().y - 0.2f, item->getPosition().z, 0.35f));

	for (auto& item : *getScene()->getGameObjects<BotPlayer>())
		places.push_back(float4(item->getPosition().x, item->getPosition().y - 0.2f, item->getPosition().z, 0.35f));

	for (auto& item : *getScene()->getGameObjects<Dynamite>())
		places.push_back(float4(item->getPosition().x, item->getPosition().y, item->getPosition().z, 0.3f));

	for (auto& item : *getScene()->getGameObjects<MagneticBomb>())
	{
		// todo: try implement negative radius for sucking in?
		float radius = item->getExploded() ? 1.f : 0.3f;
		places.push_back(float4(item->getPosition().x, item->getPosition().y, item->getPosition().z, radius));
	}
	for (auto& item : *getScene()->getGameObjects<DetonableSticky>())
		places.push_back(float4(item->getPosition().x, item->getPosition().y, item->getPosition().z, 0.3f));

	auto closestToPlayer = [player](const float4& lhs, const float4& rhs)
		{
			const float diff1 = (player - float3(lhs.x, lhs.y, lhs.z)).LengthSquared();
			const float diff2 = (player - float3(rhs.x, rhs.y, rhs.z)).LengthSquared();
			return diff1 < diff2;
		};

	// no need to complete sort, just get the closest 20.
	if (places.size() > reserved)
	{
		std::ranges::nth_element(places, places.begin() + reserved - 1, closestToPlayer);
	}

	places.resize(reserved, float4{ 0.f });
	std::ranges::copy(places, m_cbuffer_terrainColor.displaceSpheres);
}

void MarchingCubeHandler::updateMoss(float dt)
{
	Profiler::start("updateMoss");	// around 20 micro seconds
	// update diggholes
	for (float4& hole : m_diggHoles)
	{
		hole.w = max(hole.w - dt * m_diggHoleRecoverySpeed, 0.f);
		hole.y += dt * m_diggHoleRecoverySpeed * 0.5f;  // Make moss regrowth more interesting. Less risk of all moss appearing at once.
	}
	std::erase_if(m_diggHoles, [](float4& element) {return element.w <= 0.f; });

	// frustumcull to new array
	Camera& camera = Graphics::getInstance()->getActiveCamera();
	FrustumPlanes viewFrustum(camera.getBoundingFrustum());

	std::vector<float4> holesInView;
	holesInView.reserve(NR_DIGGHOLES);

	std::ranges::copy_if(m_diggHoles, std::back_inserter(holesInView), [&viewFrustum](const float4& hole)
		{
			const DirectX::BoundingSphere h(float3(hole.x, hole.y, hole.z), hole.w);
			const DirectX::ContainmentType containType = viewFrustum.Contains(h);
			return containType == DirectX::ContainmentType::CONTAINS || containType == DirectX::ContainmentType::INTERSECTS;
		});

	float3 player = getScene()->getPlayer().getPosition();
	auto closestToPlayer = [player](const float4& lhs, const float4& rhs)
		{
			const float diff1 = (player - float3(lhs.x, lhs.y, lhs.z)).LengthSquared();
			const float diff2 = (player - float3(rhs.x, rhs.y, rhs.z)).LengthSquared();
			return diff1 < diff2;
		};
	if (holesInView.size() > NR_DIGGHOLES)
	{
		// no need to complete sort, just get the closest NR_DIGGHOLES.
		std::ranges::nth_element(holesInView, holesInView.begin() + NR_DIGGHOLES - 1, closestToPlayer);
	}

	// if less than NR_DIGGHOLES, add 0:s to clear old array when copy
	holesInView.resize(NR_DIGGHOLES, float4{ 0.f });
	// copy to cb
	std::ranges::copy(holesInView, m_cbuffer_terrainColor.diggHoles);

	updateMossDisplacements();
	Profiler::stop();
}

void MarchingCubeHandler::setMossQuality(MossQualityChangedEvent::MossQualitySetting setting)
{
	using MQ = MossQualityChangedEvent::MossQualitySetting;
	m_cbuffer_terrainColor.detailSetting = 1.f;

	switch (setting)
	{
	case MQ::high:
	{
		m_cbuffer_terrainColor.maxLayers = 10.f;
		break;
	}
	case MQ::medium:
	{
		m_cbuffer_terrainColor.maxLayers = 5.f;
		break;
	}
	case MQ::low:
	{
		m_cbuffer_terrainColor.maxLayers = 3.f;
		break;
	}
	case MQ::basic:
	{
		m_cbuffer_terrainColor.maxLayers = 0.f;
		break;
	}
	case MQ::none:
	{
		m_cbuffer_terrainColor.detailSetting = 0.f;
		m_cbuffer_terrainColor.maxLayers = 0.f;
		break;
	}
	default:
		ErrorLogger::logError("Wrong moss quality setting: " + (int)setting);
	}
	m_cbuffer_terrainColor.updateBuffer();
}

void MarchingCubeHandler::clearDiggHoles()
{
	m_diggHoles.clear();
}

void MarchingCubeHandler::displayImguiShaderSettings()
{
	bool detailSetting = m_cbuffer_terrainColor.detailSetting == 1.f;
	if (ImGui::Checkbox("", &detailSetting))
	{
		m_cbuffer_terrainColor.detailSetting = detailSetting ? 1.f : 0.f;
	}

	ImGui::SameLine();
	if (ImGui::TreeNode("Fancy Terrain"))
	{
		ImGui::PushItemWidth(150);
		ImGui::DragFloat("Max layers", &m_cbuffer_terrainColor.maxLayers, 1, 1, 10);
		ImGui::DragFloat("Color setting", &m_cbuffer_terrainColor.coloringSetting, 1, 1, 10);
		ImGui::PopItemWidth();
		ImGui::TreePop();
	}
}

float3 MarchingCubeHandler::getDataFieldFlow(float3 worldPos, float localGridStepSize)
{
	// based on central difference ( df(x) = f(x+h)-f(x-h) )
	// flow points to more air
	float h = localGridStepSize;
	float3 cellId = translateWorldToDataSpace(worldPos);
	float3 flow;
	flow.x = (float)((int)getTerrainPixel(cellId + float3(h, 0, 0)).getMass() - (int)getTerrainPixel(cellId - float3(h, 0, 0)).getMass()) / 255;
	flow.y = (float)((int)getTerrainPixel(cellId + float3(0, h, 0)).getMass() - (int)getTerrainPixel(cellId - float3(0, h, 0)).getMass()) / 255;
	flow.z = (float)((int)getTerrainPixel(cellId + float3(0, 0, h)).getMass() - (int)getTerrainPixel(cellId - float3(0, 0, h)).getMass()) / 255;
	return -flow; // invert flow to point against empty space
}

float3 MarchingCubeHandler::getDataFieldFlow(int3 pixelIdx, float localGridStepSize)
{
	// based on central difference ( df(x) = f(x+h)-f(x-h) )
	// flow points to more air
	float h = localGridStepSize;
	float3 cellId = float3((float)pixelIdx.x, (float)pixelIdx.y, (float)pixelIdx.z);
	float3 flow;
	flow.x = (float)((int)getTerrainPixel(cellId + float3(h, 0, 0)).getMass() - (int)getTerrainPixel(cellId - float3(h, 0, 0)).getMass()) / 255;
	flow.y = (float)((int)getTerrainPixel(cellId + float3(0, h, 0)).getMass() - (int)getTerrainPixel(cellId - float3(0, h, 0)).getMass()) / 255;
	flow.z = (float)((int)getTerrainPixel(cellId + float3(0, 0, h)).getMass() - (int)getTerrainPixel(cellId - float3(0, 0, h)).getMass()) / 255;
	return -flow; // invert flow to point against empty space
}

void MarchingCubeHandler::visualizeDataField()
{
	float3 camPos = Graphics::getInstance()->getActiveCamera().getPosition();
	float3 camForward = Graphics::getInstance()->getActiveCamera().getForward();
	float3 pos;
	float3 camToPos;
	float3 flow;
	Transformation t;
	static float filterValue = 1;
	static float fov = 0.8f;
	static bool enable = false;
	static float offset = 1.f;
	if (ImGui::Begin("visData"))
	{
		ImGui::SliderFloat("filter", &filterValue, 0, 2);
		ImGui::SliderFloat("fov", &fov, 0.1f, 1);
		ImGui::SliderFloat("offset", &offset, 0.5f, 5);
		ImGui::Checkbox("enable", &enable);
	}
	ImGui::End();
	if (!enable)
		return;
	for (int iz = 0; iz < m_sizeZ; iz++)
	{
		pos.z = getPosition().z + iz * getScale().z / m_sizeZ;
		for (int iy = 0; iy < m_sizeY; iy++)
		{
			pos.y = getPosition().y + iy * getScale().y / m_sizeY;
			for (int ix = 0; ix < m_sizeX; ix++)
			{
				pos.x = getPosition().x + ix * getScale().x / m_sizeX;
				camToPos = pos - camPos;
				camToPos.Normalize();
				if (camForward.Dot(camToPos) > fov)
				{
					t.setPosition(pos);
					float3 flow = getDataFieldFlow(pos, offset);
					t.lookTo(flow);
					float3 color = float3(1) * flow.Length();
					if (flow.Length() > filterValue) {
						Graphics::getInstance()->debugDraw_model("cube.fbx", pos - t.getForward() * 0.05f, t.getRotation(), float3(0.02f, 0.02f, 0.02f), color);
						Graphics::getInstance()->debugDraw_model("cube.fbx", pos, t.getRotation(), float3(0.01f, 0.01f, 0.05f), color);
					}
				}
			}
		}
	}
}

void MarchingCubeHandler::initOctree()
{
	float3 worldStride(float3(1, 1, 1) / s_nrCubes); // local chunk size
	size_t cap = (size_t)pow(s_nrCubes, 3); // element count
	int branching = max((int)floor(log2(s_nrCubes)), 1); // optimal branching steps
	m_octree->initilize(DirectX::BoundingBox(float3(0.5f), float3(0.5f)), branching, 1, cap);
	for (size_t x = 0; x < s_nrCubes; x++)
	{
		for (size_t y = 0; y < s_nrCubes; y++)
		{
			for (size_t z = 0; z < s_nrCubes; z++)
			{
				//if (m_mcs[x][y][z].getTriangleDataSize() <= 0)
				//	continue;
				float3 pos = float3((float)x, (float)y, (float)z) * worldStride;
				float3 size = worldStride;
				DirectX::BoundingBox bb(pos + size * 0.5f, size * 0.49f);
				m_octree->add(bb, OctreeItem(), false);
				OctreeItem& item = m_octree->operator[](m_octree->size() - 1);
				item.mcPtr = &m_mcs[x][y][z];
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
	if (rayDirection.Length() < 0.00001f || distance < 0.00001f)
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

	float3 lPoint, lNormal;
	if (longRaycast_localSpace(lrayPos, lrayDir, lrayDistance, lPoint, lNormal)) {
		// position
		intersectionPosition = float3::Transform(lPoint, mWorld);
		// normal
		intersectionNormal = float3::TransformNormal(lNormal, mInvTraWorld);
		intersectionNormal.Normalize();
		// distance
		distance = (intersectionPosition - rayPosition).Length();
		return true;
	}
	return false;
}

bool MarchingCubeHandler::longRaycast_localSpace(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	if (rayDirection.Length() < 0.00001f || distance < 0.00001f)
		return false;

	// cull octree
	std::vector<OctreeItem*> cubes;
	float octreeDistance = distance;
	m_octree->cullElements(rayPosition, rayDirection, octreeDistance, cubes);
	m_rayInfo.totalCubes = (size_t)pow(s_nrCubes, 3);
	m_rayInfo.culledCubes = cubes.size();

	// check intersected cubes
	std::vector<CubeIntersection> intersectedCubes;
	intersectedCubes.reserve(cubes.size());
	for (size_t i = 0; i < cubes.size(); i++)
	{
		float cubeDistance = 0;
		DirectX::BoundingBox cubeBB = (*cubes[i]).mcPtr->getBoundingBox();
		if (cubeBB.Contains(rayPosition) || (cubeBB.Intersects(rayPosition, rayDirection, cubeDistance) && cubeDistance <= distance))
		{
			CubeIntersection cubeTest;
			cubeTest.cube = cubes[i]->mcPtr;
			cubeTest.distance = cubeDistance;
			intersectedCubes.push_back(cubeTest);
		}
	}
	// sort intersected cubes
	std::ranges::sort(intersectedCubes, std::less(), &CubeIntersection::distance);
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
		triTotal += intersectedCubes[i].cube->getTriangleDataSize() / 3;
		MarchingCube* cube = intersectedCubes[i].cube;
		float lrayCubeDistance = distance;
		float3 cubeIntersectionPoint, cubeIntersectionNormal;
		if (cube->raycast(rayPosition, rayDirection, lrayCubeDistance, cubeIntersectionPoint, cubeIntersectionNormal, triTests))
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
		intersectionPosition = lPoint;
		// normal
		intersectionNormal = lNormal;
		// distance
		distance = (intersectionPosition - rayPosition).Length();
		return true; // hit 
	}
	else
		return false; // miss
}

void MarchingCubeHandler::setupVoronoiColoring() {

	std::vector<VoronoiPoint> perlinPoints;
	perlinPoints.resize(m_voronoiColoringParams.nrOfPalettePoints);
	const int randOffset = rand();
	for (size_t i = 0; i < perlinPoints.size(); i++)
	{
		perlinPoints[i].pos = float3(RandomFloat(), RandomFloat(), RandomFloat());
		int colCount = (int)Mineral::s_mineralColors.size() / 3; // Note: list contains 3 similar color variation for each unique color. Only pick the unique colors and not their slight variations.
		int colIdx = ((randOffset + i) % colCount) * 3;
		perlinPoints[i].color = Mineral::s_mineralColors[colIdx];
	}

	m_voronoiPoints.resize(m_voronoiColoringParams.nrOfVoronoiPoints);
	for (auto& voronoiPoint : m_voronoiPoints)
	{
		voronoiPoint.pos = float3(RandomFloat(), RandomFloat(), RandomFloat());
		float3 color;
		float factorSum = 0.f;
		for (const auto& perlinPoint : perlinPoints)
		{
			float dist = (voronoiPoint.pos - perlinPoint.pos).Length();
			float factor = pow(m_voronoiColoringParams.paletteBlurExponent, -dist);
			factorSum += factor;
			color += factor * perlinPoint.color;
		}
		color /= factorSum;
		voronoiPoint.color = color;
	}
}

void MarchingCubeHandler::updateVoronoiColoring()
{
	setupVoronoiColoring();
	runAllMarchingCubes();
}

bool MarchingCubeHandler::shortRaycast(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	if (rayDirection.Length() < 0.00001f || distance < 0.00001f)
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

	float3 lPoint, lNormal;
	if (shortRaycast_localSpace(lrayPos, lrayDir, lrayDistance, lPoint, lNormal)) {
		// position
		intersectionPosition = float3::Transform(lPoint, mWorld);
		// normal
		intersectionNormal = float3::TransformNormal(lNormal, mInvTraWorld);
		intersectionNormal.Normalize();
		// distance
		distance = (intersectionPosition - rayPosition).Length();
		return true;
	}
	return false;
}

bool MarchingCubeHandler::shortRaycast_localSpace(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	if (rayDirection.Length() < 0.00001f || distance < 0.00001f)
		return false;

	float3 rayDestination = rayPosition + rayDirection * distance;

	// find chunks
	float3 cubeSize = float3(1.f) / s_nrCubes;
	float3 cube1IdxF = rayPosition / cubeSize;
	float3 cube2IdxF = rayDestination / cubeSize;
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
				float lrayCubeDistance = distance;
				float3 cubeIntersectionPoint, cubeIntersectionNormal;
				if (cube->raycast(rayPosition, rayDirection, lrayCubeDistance, cubeIntersectionPoint, cubeIntersectionNormal, triTests))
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
		intersectionPosition = lPoint;
		// normal
		intersectionNormal = lNormal;
		// distance
		distance = (intersectionPosition - rayPosition).Length();
		return true; // hit 
	}
	else
		return false; // miss
}

bool MarchingCubeHandler::raycast_localSpace(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPosition, float3& intersectionNormal)
{
	if (rayDirection.Length() < 0.00001f || distance < 0.00001f)
		return false;

	if (distance <= 1.f / s_nrCubes)
		return shortRaycast_localSpace(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal);
	else
		return longRaycast_localSpace(rayPosition, rayDirection, distance, intersectionPosition, intersectionNormal);
}

void MarchingCubeHandler::initCubes()
{
	int3 dataStride(m_sizeX / s_nrCubes, m_sizeY / s_nrCubes, m_sizeZ / s_nrCubes);
	int3 startDataPos(0);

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

				m_mcs[x][y][z].bindColorBuffer(m_cbuffer_terrainColor);

				m_mcs[x][y][z].setVoronoiPoints(&m_voronoiPoints);
			}
		}
	}
}

float3 MarchingCubeHandler::sampleTerrainColor(float3 worldPosition)
{
	float3 localPosition = float3::Transform(worldPosition, getMatrix().Invert());
	return sampleTerrainColor_localSpace(localPosition);
}

float3 MarchingCubeHandler::sampleTerrainColor_localSpace(float3 localPosition)
{
	auto closestToPosition = [&](VoronoiPoint& lhs, VoronoiPoint& rhs)
		{
			const float dist = (lhs.pos - localPosition).LengthSquared();
			const float dist2 = (rhs.pos - localPosition).LengthSquared();
			return dist < dist2;
		};
	const VoronoiPoint pickedVoiPoint = *std::ranges::min_element(m_voronoiPoints, closestToPosition);

	return pickedVoiPoint.color;
}

void MarchingCubeHandler::runAllMarchingCubes(Physics& physics)
{
	Profiler::start("RunAllMarchingCubes");

	// create mesh
	ThreadPool* tp = ThreadPool::getInstance();
	for (int z = 0; z < s_nrCubes; z++)
	{
		tp->queue([this, z, &physics] {
			for (int y = 0; y < s_nrCubes; y++)
			{
				for (int x = 0; x < s_nrCubes; x++)
				{
					m_mcs[x][y][z].runMarchingCubes(physics, getMatrix(), getScale());
				}
			}
			});
	}
	tp->WaitForAll();
	m_marchingCubeQueue.clear();
	m_marchingCubeQueueLookup.reset();

	Profiler::stop();
}

void MarchingCubeHandler::runQueuedMarchingCubes(Physics& physics)
{
	Profiler::start("RunQueuedMarchingCubes");

	ThreadPool* tp = ThreadPool::getInstance();
	for (int3& id : m_marchingCubeQueue)
	{
		tp->queue([this, id, &physics] {
			m_mcs[id.x][id.y][id.z].runMarchingCubes(physics, getMatrix(), getScale());
			});
	}
	tp->WaitForAll();
	m_marchingCubeQueue.clear();
	m_marchingCubeQueueLookup.reset();

	Profiler::stop();
}

void MarchingCubeHandler::runAllMarchingCubes()
{
	Profiler::start("RunAllMarchingCubes_without_physics");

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
	m_marchingCubeQueueLookup.reset();

	Profiler::stop();
}

void MarchingCubeHandler::runQueuedMarchingCubes()
{
	Profiler::start("RunQueuedMarchingCubes");

	ThreadPool* tp = ThreadPool::getInstance();
	for (int3 id : m_marchingCubeQueue)
	{
		// update terrain mesh
		tp->queue([this, id] {
			m_mcs[id.x][id.y][id.z].runMarchingCubes();
			});
	}
	tp->WaitForAll();
	m_marchingCubeQueue.clear();
	m_marchingCubeQueueLookup.reset();

	Profiler::stop();
	//if (m_marchingCubeQueue.size() > 0)
		//std::cout << "terrain is " << getTriangleMeshSize() / 1000000.f << "M bytes\n";
}

void MarchingCubeHandler::setTerrainData(int sizeX, int sizeY, int sizeZ, MCVoxel arr[])
{
	m_sizeX = sizeX;
	m_sizeY = sizeY;
	m_sizeZ = sizeZ;
	m_totalSize = m_sizeX * m_sizeY * m_sizeZ;

	std::shared_ptr<MCVoxel[]> sp(arr);
	m_terrainData.swap(sp);
}

void MarchingCubeHandler::setTerrainData(int sizeX, int sizeY, int sizeZ, std::shared_ptr<MCVoxel[]> sp)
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
	for (const auto& point : m_structurePoints)
	{
		float4x4 translation = float4x4::CreateTranslation(point.pos + getPosition());
		float4x4 scale = float4x4::CreateScale(point.radius);
		float4x4 mat = scale * translation;

		Graphics::getInstance()->debugDraw_model("sphere.fbx", mat, float3::One);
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
					setTerrainPixel((int)roundf(ix), (int)roundf(iy), (int)roundf(iz), MCVoxel::Fill(VoxelSubType::Dirt));
				else
					setTerrainPixel((int)roundf(ix), (int)roundf(iy), (int)roundf(iz), MCVoxel::Empty);

				if (iy == 0 || (m_sizeY * 0.6) < iy)
					setTerrainPixel((int)roundf(ix), (int)roundf(iy), (int)roundf(iz), MCVoxel::Empty);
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
		damageSphere(float3(x, y, z), radius, 1.f);
	}
}

float samplePerlin(const std::vector<float3>& perlinPoints, float2 point) {
	double perlin = 0.f;
	double factorSum = 0.f;
	for (size_t i = 0; i < perlinPoints.size(); i++)
	{
		float2 perlinPoint(perlinPoints[i].x, perlinPoints[i].y);
		double perlinStrength = perlinPoints[i].z;
		double dist = (double)(point - perlinPoint).Length();
		double factor = pow(pow(10., 70.), -dist);
		factorSum += factor;
		perlin += factor * perlinStrength;
	}
	perlin /= factorSum;
	return (float)perlin;
}
void MarchingCubeHandler::generateData_fill()
{
	std::vector<float3> perlinNoisePoints;
	float volume = getScale().x * getScale().x * 1.f;
	int points = (int)round(volume);
	for (size_t i = 0; i < points; i++)
		perlinNoisePoints.push_back(float3(RandomFloat(), RandomFloat(), RandomFloat()));

	std::vector<std::vector<float>> perlinTexture;
	perlinTexture.resize(m_sizeX);
	for (size_t ix = 0; ix < perlinTexture.size(); ix++)
	{
		perlinTexture[ix].resize(m_sizeY);
		for (size_t iy = 0; iy < perlinTexture[ix].size(); iy++)
		{
			perlinTexture[ix][iy] = samplePerlin(perlinNoisePoints, float2((float)ix / m_sizeX, (float)iy / m_sizeY));
		}
	}

	float scale = getScale().x;
	for (int iz = 0; iz < m_sizeZ; iz++)
	{
		for (int iy = 0; iy < m_sizeY; iy++)
		{
			for (int ix = 0; ix < m_sizeX; ix++)
			{
				float3 np = float3((float)ix, (float)iy, (float)iz) / float3((float)m_sizeX, (float)m_sizeY, (float)m_sizeZ);
				float3 wp = np * scale;

				float perlinX = perlinTexture[iy][iz];
				float perlinY = perlinTexture[ix][iz];
				float perlinZ = perlinTexture[ix][iy];

				float waveMin = 0.f;
				float waveMax = 0.6f;
				float smoothDist = 0.4f;
				float waveFX = Map(perlinX, 0, 1, waveMin, waveMax);
				float waveFY = Map(perlinY, 0, 1, waveMin, waveMax);
				float waveFZ = Map(perlinZ, 0, 1, waveMin, waveMax);
				float lerpFX1 = Clamp<float>(Map(wp.x - waveFX, 0, smoothDist, 1, 0), 0, 1);
				float lerpFX2 = Clamp<float>(Map(abs(wp.x - scale) - waveFX, 0, smoothDist, 1, 0), 0, 1);
				float lerpFY1 = Clamp<float>(Map(wp.y - waveFY, 0, smoothDist, 1, 0), 0, 1);
				float lerpFY2 = Clamp<float>(Map(abs(wp.y - scale) - waveFY, 0, smoothDist, 1, 0), 0, 1);
				float lerpFZ1 = Clamp<float>(Map(wp.z - waveFZ, 0, smoothDist, 1, 0), 0, 1);
				float lerpFZ2 = Clamp<float>(Map(abs(wp.z - scale) - waveFZ, 0, smoothDist, 1, 0), 0, 1);
				float lerpF = 0.f;
				for (float v : {lerpFX1, lerpFX2, lerpFY1, lerpFY2, lerpFZ1, lerpFZ2})
					lerpF = max(lerpF, v);
				MCVoxel vox;
				vox.setComponent(VoxelSubType::Bedrock, UINT8(lerpF * 255.f));
				vox.setComponent(VoxelSubType::Dirt, UINT8((1.f - lerpF) * 255.f));
				// set terrain data
				setTerrainPixel(ix, iy, iz, vox);
			}
		}
	}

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
	srand(seed);
	// "warm up" the rand a bit so that the first calls are not always the same
	for (int i = 0; i < 10000; i++)
	{
		rand();
	}
	generateData_fill();
	setupVoronoiColoring();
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
	m_latestSeed = seed;
	ls.createBasicRuleSet();

	std::vector<CaveCarver::StructurePoint> newPoints;

	int nrOfCaves[] = { 10,0,0 };	// caveSize 3,4,5

	if (sx > 21.f)
	{
		nrOfCaves[1] += 2;
	}
	if (sx > 41.f)
	{
		nrOfCaves[2] += 2;
	}

	for (int iCaveSize = 0; iCaveSize < 3; iCaveSize++)
	{
		for (size_t i = 0; i < nrOfCaves[iCaveSize]; i++)
		{
			str = ls.runSentence("K", iCaveSize + 3);
			float3 pos = getPosition() + float3(RandomFloat(0, 1), RandomFloat(0, 0.4f), RandomFloat(0, 1)) * getScale();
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
		float3 pos = float3::Transform(m_playerSpawnPositions.at(i), getMatrix());
		float3 dir = float3(RandomFloat(-1.f, 1.f), RandomFloat(-0.1f, 0.1f), RandomFloat(-1.f, 1.f));
		str = ls.runSentence("K", 2);

		// Creates all the structure points based on the provided information
		cc.createStructurePoints(str, pos, dir);
		m_playerSpawnPositions.at(i) = pos;
	}

	// Readjust points so they are within the terrain
	cc.ajustPointsToTerrain(*this);
	m_structurePoints.insert(m_structurePoints.end(), cc.getStructurePoints().begin(), cc.getStructurePoints().end());
	playerSpawnStructurePoints.insert(playerSpawnStructurePoints.end(), cc.getStructurePoints().begin(), cc.getStructurePoints().end());
	cc.carveData(*this);

	// smooth terrain with 4 iterations
	for (size_t i = 0; i < 4; i++)
		smoothTerrain();

	// move player spawn to nearest structure point, since they have been adjusted
	for (size_t i = 0; i < nrOfPlayers; i++)
	{
		const auto& nearestPoint = *std::ranges::min_element(playerSpawnStructurePoints, std::less(),
			[playerPos = m_playerSpawnPositions.at(i)](CaveCarver::StructurePoint structurePoint)
			{
				return (playerPos - structurePoint.pos).LengthSquared();
			});

		m_playerSpawnPositions.at(i) = nearestPoint.pos;
	}
	Profiler::stop();
}

void MarchingCubeHandler::placeDecor()
{
	const float4x4 worldMatrix = getMatrix();
	const float4x4 invWorldMatrix = getMatrix().Invert();

	const int DECOR_COUNT = 5;
	const int MINERAL_COUNT = 1;
	m_decor = {
		DecorCollection("Particle1.fbx"),
		DecorCollection("Particle2.fbx"),
		DecorCollection("Particle3.fbx"),
		DecorCollection("Particle4.fbx"),
		DecorCollection("Particle5.fbx"),

		//DecorCollection("Mineral_type0_particle.fbx"),
		//DecorCollection("Mineral_type1_particle.fbx"),
		//DecorCollection("Mineral_type2_particle.fbx"),
		//DecorCollection("Mineral_type3_particle.fbx"),
	};

	size_t decorCounterPlaced = 0;
	for (int iz = 0; iz < m_sizeX; iz++)
	{
		for (int iy = 0; iy < m_sizeY; iy++)
		{
			for (int ix = 0; ix < m_sizeX; ix++)
			{
				int3 node = int3(ix, iy, iz);
				if (isOnEdge(node)) {
					if (RandomFloat(0, 1) > 0.2f)
						continue;

					float3 intersectPos, intersectDir;
					float3 rayPos = float3((float)ix / m_sizeX, (float)iy / m_sizeY, (float)iz / m_sizeZ);
					float3 rayDir = Normalize(float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1)));
					float distance = 1.f;

					if (raycast_localSpace(rayPos, rayDir, distance, intersectPos, intersectDir)) {
						if (intersectDir.Dot(float3::Up) < 0.6f)
							continue;

						size_t decorCollIdx = size_t(rand() % DECOR_COUNT);
						DecorCollection& collection = m_decor.at(decorCollIdx);
						Transformation transform;
						transform.setPosition(float3::Transform(intersectPos, worldMatrix));
						float3 randDir = float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1));
						randDir.Normalize();
						transform.setRotation(DirectX::SimpleMath::Quaternion::CreateFromAxisAngle(randDir, RandomFloat(0, DirectX::XM_2PI)));
						transform.setScale(RandomFloat(1.0f, 4.f));
						//float3 color = getTerrainColorFromLocalPosition(intersectPos, intersectDir);
						float3 color = sampleTerrainColor_localSpace(intersectPos);
						DecorCollection::DecorInstance instance = { transform.getMatrix(), color };
						collection.m_instances.push_back(instance);
						decorCounterPlaced++;

						{ // insert ref in octree item
							DirectX::BoundingBox bb = DirectX::BoundingBox(float3::Zero, float3::Zero);
							// Note: Is causing issues due to asynchrounous mesh loading.
							if (collection.resource.isLoaded())
								bb = collection.resource.get().getLocalBoundingBox();
							bb.Transform(bb, transform.getMatrix()); // to world space
							bb.Transform(bb, invWorldMatrix); // to local terrain space

							OctreeItem::DecorRef ref;
							ref.decorCollIdx = decorCollIdx;
							ref.decorInstIdx = collection.m_instances.size() - 1;

							std::vector<OctreeItem*> cubes;
							m_octree->cullElements(bb, cubes);
							for (size_t i = 0; i < cubes.size(); i++)
							{
								cubes[i]->decorRefs.push_back(ref);
							}
						}
					}
				}
			}
		}
	}

	// mini mineral scraps
	//{
	//	size_t mineralCounterPlaced = 0;
	//	Scene* scene = getScene();
	//	if (scene != nullptr) {
	//		const std::vector<std::shared_ptr<Mineral>>* minerals = scene->getGameObjects<Mineral>();
	//		if (minerals != nullptr) {
	//			for (size_t iMineral = 0; iMineral < minerals->size(); iMineral++)
	//			{
	//				const Mineral& mineral = *minerals->at(iMineral).get();
	//				float3 position = mineral.getPosition();
	//				float3 normal = mineral.getForward();
	//				float3 color = mineral.getColor();

	//				for (size_t iScraps = 0; iScraps < 30; iScraps++)
	//				{
	//					const float rayPointOffset = 0.5f;
	//					float3 rayPos = position + normal * rayPointOffset;
	//					float3 rayDir = -normal;
	//					float rayDistance = rayPointOffset * 2;
	//					float coneMaxAngle = DegreeToRadian(30);
	//					float coneMinAngle = DegreeToRadian(15);
	//					float rayAngle = RandomFloat(coneMinAngle, coneMaxAngle);
	//					rayDir = CreateVectorFromCone(rayDir, rayAngle, RandomFloat(0, DirectX::XM_2PI));

	//					float3 intersectPos, intersectDir;
	//					if (raycast_worldSpace(rayPos, rayDir, rayDistance, intersectPos, intersectDir)) {

	//						DecorCollection& collection = m_decor.at(RandomInt(DECOR_COUNT, DECOR_COUNT + MINERAL_COUNT - 1)); // random mineral
	//						Transformation transform;
	//						transform.setPosition(intersectPos);
	//						float3 randDir = intersectDir;
	//						float dirAngle = RandomFloat(0, 0);
	//						randDir = CreateVectorFromCone(intersectDir, dirAngle, 0);
	//						transform.setRotation(DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(float4x4::CreateLookAt(float3(0.f), randDir, float3::Up)));
	//						//transform.rotateByAxis(Normalize(intersectDir.Cross(float3::Up)), DegreeToRadian(90));
	//						//transform.rotateByAxis(intersectDir, RandomFloat(0, DirectX::XM_2PI));
	//						float minScale = 0.2f;
	//						float maxScale = 1.2f;
	//						float scaleInterpolation = Map(rayAngle, coneMinAngle, coneMaxAngle, maxScale, minScale);
	//						transform.setScale(scaleInterpolation);
	//						DecorCollection::DecorInstance instance = { transform.getMatrix(), color };
	//						collection.m_instances.push_back(instance);
	//						mineralCounterPlaced++;
	//					}
	//				}
	//			}
	//		}
	//	}
	//	std::cout << "Minerals Placed: " << mineralCounterPlaced << std::endl;
	//}
}

void MarchingCubeHandler::forEachVoxelInVolume(float3 worldPos, float worldRadius, std::function<void(MCVoxel& voxel, float distanceFromCenter)> func)
{
	float3 pos = translateWorldToDataSpace(worldPos);
	float voxelLength = getScale().x / m_sizeX;
	float radius = worldRadius / voxelLength;

	// for each voxel in sphere
	for (int iz = (int)max(0, floorf(pos.z - radius)); iz < (int)min(ceilf(pos.z + radius), m_sizeZ - 1); iz++)
	{
		for (int iy = (int)max(0, floorf(pos.y - radius)); iy < (int)min(ceilf(pos.y + radius), m_sizeY - 1); iy++)
		{
			for (int ix = (int)max(0, floorf(pos.x - radius)); ix < (int)min(ceilf(pos.x + radius), m_sizeX - 1); ix++)
			{
				float length = (pos - float3((float)ix, (float)iy, (float)iz)).Length();
				if (length < radius)
				{
					MCVoxel voxel = getTerrainPixel(ix, iy, iz);
					const MCVoxel voxelCopy = voxel;
					func(voxel, length * voxelLength);
					setTerrainPixel(ix, iy, iz, voxel);
					bool anyMassDiff = false;
					for (size_t i = 0; i < (UINT8)VoxelSubType::LENGTH; i++)
					{
						if (voxel.getComponent((VoxelSubType)i) != voxelCopy.getComponent((VoxelSubType)i)) {
							anyMassDiff = true;
							break;
						}
					}
					if (anyMassDiff)
						queueMarchingCube_pixelIndex(int3(ix, iy, iz));
				}
			}
		}
	}
}

void MarchingCubeHandler::forEachVoxelInVolume(float3 worldPos, float worldRadius, std::function<void(MCVoxel voxel, float distanceFromCenter)> func)
{
	float3 pos = translateWorldToDataSpace(worldPos);
	float voxelLength = getScale().x / m_sizeX;
	float radius = worldRadius / voxelLength;

	// for each voxel in sphere
	for (int iz = (int)max(0, floorf(pos.z - radius)); iz < (int)min(ceilf(pos.z + radius), m_sizeZ - 1); iz++)
	{
		for (int iy = (int)max(0, floorf(pos.y - radius)); iy < (int)min(ceilf(pos.y + radius), m_sizeY - 1); iy++)
		{
			for (int ix = (int)max(0, floorf(pos.x - radius)); ix < (int)min(ceilf(pos.x + radius), m_sizeX - 1); ix++)
			{
				float length = (pos - float3((float)ix, (float)iy, (float)iz)).Length();
				if (length < radius)
				{
					MCVoxel voxel = getTerrainPixel(ix, iy, iz);
					func(voxel, length * voxelLength);
				}
			}
		}
	}
}

float3 MarchingCubeHandler::getVoxelSize() const
{
	return getScale() / float3((float)m_sizeX, (float)m_sizeY, (float)m_sizeZ);
}

void MarchingCubeHandler::damageSphere(float3 worldPos, float worldRadius, float smoothingDataRange)
{
	Profiler::start("damageSphere");
	const float3 pos = translateWorldToDataSpace(worldPos);
	const float radius = translateWorldLengthToDataSpace(worldRadius);

	//raise destruction
	for (int iz = (int)max(0, floorf(pos.z - radius)); iz < (int)min(ceilf(pos.z + radius), m_sizeZ - 1); iz++)
	{
		for (int iy = (int)max(0, floorf(pos.y - radius)); iy < (int)min(ceilf(pos.y + radius), m_sizeY - 1); iy++)
		{
			for (int ix = (int)max(0, floorf(pos.x - radius)); ix < (int)min(ceilf(pos.x + radius), m_sizeX - 1); ix++)
			{
				float3 testAgainst = float3((float)ix, (float)iy, (float)iz);
				float length = (pos - testAgainst).Length();
				if (length < radius)
				{
					float falloff = Map(length, radius - smoothingDataRange, radius, 1, 0);
					float pixelFade = Clamp<float>(falloff, 0, 1);
					UINT8 voxelDamage = UINT8(pixelFade * 255.f);
					MCVoxel pix = getTerrainPixel(ix, iy, iz);
					if (!pix.isProtected()) {
						pix.destroy(voxelDamage);
						setTerrainPixel(ix, iy, iz, pix);
						queueMarchingCube_pixelIndex(int3(ix, iy, iz));
					}
				}
			}
		}
	}
	Profiler::stop();

	// destroy decor
	eraseDecor_sphere(worldPos, worldRadius);
	addDiggHole(worldPos, worldRadius);
}

void MarchingCubeHandler::damageSphere(float3 worldPos, float worldRadius, float smoothingDataRange, std::array<float, (UINT8)VoxelSubType::LENGTH>& destroyedComponents)
{
	Profiler::start("damageSphere");
	float3 pos = translateWorldToDataSpace(worldPos);
	const float radius = translateWorldLengthToDataSpace(worldRadius);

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
					float falloff = Map(length, radius - smoothingDataRange, radius, 1, 0);
					float pixelFade = Clamp<float>(falloff, 0, 1);
					UINT8 voxelDamage = UINT8(pixelFade * 255.f);
					MCVoxel pix = getTerrainPixel(ix, iy, iz);
					if (!pix.isProtected()) {
						MCVoxel pixCopy = pix;
						pix.destroy(voxelDamage);
						setTerrainPixel(ix, iy, iz, pix);
						queueMarchingCube_pixelIndex(int3(ix, iy, iz));

						for (size_t i = 0; i < (UINT8)VoxelSubType::LENGTH; i++) {
							destroyedComponents[i] += pixCopy.getComponent((VoxelSubType)i) - pix.getComponent((VoxelSubType)i);
						}
					}
				}
			}
		}
	}
	Profiler::stop();

	// destroy decor
	eraseDecor_sphere(worldPos, worldRadius);
	addDiggHole(worldPos, worldRadius);
}

void MarchingCubeHandler::checkComponentDestruction(float3 worldPos, float worldRadius, float smoothingDataRange, std::array<float, (UINT8)VoxelSubType::LENGTH>& destroyedComponents) const
{
	float3 pos = translateWorldToDataSpace(worldPos);
	const float radius = translateWorldLengthToDataSpace(worldRadius);

	//check destruction
	for (int iz = (int)max(0, floorf(pos.z - radius)); iz < (int)min(ceilf(pos.z + radius), m_sizeZ - 1); iz++)
	{
		for (int iy = (int)max(0, floorf(pos.y - radius)); iy < (int)min(ceilf(pos.y + radius), m_sizeY - 1); iy++)
		{
			for (int ix = (int)max(0, floorf(pos.x - radius)); ix < (int)min(ceilf(pos.x + radius), m_sizeX - 1); ix++)
			{
				float length = (pos - float3((float)ix, (float)iy, (float)iz)).Length();
				if (length < radius)
				{
					float falloff = Map(length, radius - smoothingDataRange, radius, 1, 0);
					float pixelFade = Clamp<float>(falloff, 0, 1);
					UINT8 voxelDamage = UINT8(pixelFade * 255.f);
					MCVoxel pix = getTerrainPixel(ix, iy, iz);
					if (!pix.isProtected()) {
						MCVoxel pixCopy = pix;
						pix.destroy(voxelDamage);

						for (size_t i = 0; i < (UINT8)VoxelSubType::LENGTH; i++) {
							destroyedComponents[i] += pixCopy.getComponent((VoxelSubType)i) - pix.getComponent((VoxelSubType)i);
						}
					}
				}
			}
		}
	}
}

void MarchingCubeHandler::damageCylinder(float3 pos, float radius, float height, UINT8 strength)
{
	Profiler::start("damageCylinder");
	pos = translateWorldToDataSpace(pos);
	radius = translateWorldLengthToDataSpace(radius);
	height = translateWorldLengthToDataSpace(height);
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
					MCVoxel v = getTerrainPixel(ix, iy, iz);
					UINT8 newValue = (UINT8)round(max(float(v.getMass()) - strength * falloff, 0.f));
					v.setMassAndKeepProportions(newValue);
					setTerrainPixel(ix, iy, iz, v);
					queueMarchingCube_pixelIndex(int3(ix, iy, iz));
				}
			}
		}
	}
	Profiler::stop();
}

void MarchingCubeHandler::smoothTerrain()
{
	static const std::vector<int3> sampleOffsets = {
		int3(1, 0, 0),
		int3(-1, 0, 0),
		int3(0, 1, 0),
		int3(0, -1, 0),
		int3(0, 0, 1),
		int3(0, 0, -1),
	};

	for (int iz = 0; iz < m_sizeZ; iz++)
	{
		for (int iy = 0; iy < m_sizeY; iy++)
		{
			for (int ix = 0; ix < m_sizeX; ix++)
			{
				int3 point = int3(ix, iy, iz);
				float3 normal = getDataFieldFlow(point, 1.f);
				if (normal.Length() < 0.0001f)
					continue;
				normal.Normalize();
				float tilt = normal.Dot(float3::Up);
				if (tilt > 0.6f) {
					MCVoxel pointFill = getTerrainPixel(ix, iy, iz);

					// collect samples
					std::vector<MCVoxel> samples;
					samples.reserve(sampleOffsets.size() + 1);
					for (size_t iSample = 0; iSample < sampleOffsets.size(); iSample++) {
						int3 sampleIdx = point + sampleOffsets[iSample];
						samples.push_back(getTerrainPixel(sampleIdx.x, sampleIdx.y, sampleIdx.z));
					}
					samples.push_back(pointFill);
					// average samples
					MCVoxel smoothedSample = pointFill;
					int avg = 0;
					for (size_t iSample = 0; iSample < samples.size(); iSample++)
						avg += samples[iSample].getComponent(VoxelSubType::Dirt);
					smoothedSample.setComponent(VoxelSubType::Dirt, avg / (int)samples.size());
					setTerrainPixel(ix, iy, iz, smoothedSample);

					// enqueue 
					queueMarchingCube_pixelIndex(point);
				}
			}
		}
	}
}

void MarchingCubeHandler::syncSphereDestruction(float3 worldPos, float worldRadius, float smoothingDataRange)
{
	ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage(NetworkMessage::SphereDestruction, NetworkMessageDestination::Others);
	msg << worldPos << worldRadius << smoothingDataRange;
	msg.send();
}

void MarchingCubeHandler::updateProtectedArea(size_t& protectedAreaId, float3 worldPos, float worldRadius)
{
	if (protectedAreaId != 0) {
		if (m_protectedAreas.contains(protectedAreaId)) {
			// remove protection on old data
			ProtectedArea area = m_protectedAreas[protectedAreaId];
			forEachVoxelInVolume(area.worldPos, area.worldRadius, [](MCVoxel& voxel, float distFromCenter) {
				voxel.modifyProtection(-1);
				});
		}
		else {
			return; // id doesnt exist
		}
	}
	else {
		// give new id
		protectedAreaId = m_protectedAreaIdGen;
		m_protectedAreaIdGen++;
	}
	// update area
	m_protectedAreas[protectedAreaId] = { worldPos, worldRadius };
	ProtectedArea area = m_protectedAreas[protectedAreaId];
	forEachVoxelInVolume(area.worldPos, area.worldRadius, [](MCVoxel& voxel, float distFromCenter) {
		voxel.modifyProtection(1);
		});
}

void MarchingCubeHandler::removeProtectedArea(size_t& protectedAreaId)
{
	if (m_protectedAreas.contains(protectedAreaId)) {
		ProtectedArea area = m_protectedAreas[protectedAreaId];
		forEachVoxelInVolume(area.worldPos, area.worldRadius, [](MCVoxel& voxel, float distFromCenter) {
			voxel.modifyProtection(-1);
			});
		m_protectedAreas.erase(protectedAreaId);
	}
	protectedAreaId = 0;
}

void MarchingCubeHandler::placeSphere(float3 worldPos, float worldRadius, float strength, float smoothingDataRange)
{
	Profiler::start("placeSphere");
	float3 pos = translateWorldToDataSpace(worldPos);
	const float radius = translateWorldLengthToDataSpace(worldRadius);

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
					float falloff = Map(length, radius - smoothingDataRange, radius, 1, 0);
					float pixelFade = Clamp<float>(falloff, 0, 1);
					UINT8 voxelAdd = UINT8(pixelFade * strength * 255.f);
					MCVoxel pix = getTerrainPixel(ix, iy, iz);
					if (!pix.isProtected()) {
						MCVoxel pixCopy = pix;
						pix.place(voxelAdd, VoxelSubType::Foam);
						setTerrainPixel(ix, iy, iz, pix);
						queueMarchingCube_pixelIndex(int3(ix, iy, iz));
					}
				}
			}
		}
	}
	Profiler::stop();

	// destroy decor
	eraseDecor_sphere(worldPos, worldRadius);
	addDiggHole(worldPos, worldRadius);
}

void MarchingCubeHandler::damageSphereAtEdge(float3 worldPos, float worldRadius, float strength, float smoothingDataRange, std::array<float, (UINT8)VoxelSubType::LENGTH>& destroyedComponents)
{
	Profiler::start("damageSphereAtEdge");
	const float3 pos = translateWorldToDataSpace(worldPos);
	const float radius = translateWorldLengthToDataSpace(worldRadius);

	//raise destruction
	for (int iz = (int)max(0, floorf(pos.z - radius)); iz < (int)min(ceilf(pos.z + radius), m_sizeZ - 1); iz++)
	{
		for (int iy = (int)max(0, floorf(pos.y - radius)); iy < (int)min(ceilf(pos.y + radius), m_sizeY - 1); iy++)
		{
			for (int ix = (int)max(0, floorf(pos.x - radius)); ix < (int)min(ceilf(pos.x + radius), m_sizeX - 1); ix++)
			{
				float3 testAgainst = float3((float)ix, (float)iy, (float)iz);
				float length = (pos - testAgainst).Length();
				if (length < radius)
				{
					bool validDataNode = isInsideEdge(int3(ix, iy, iz)) || getTerrainPixel(ix, iy, iz).getMass() < m_surfaceValue;
					if (validDataNode) {
						float falloff = Map(length, radius - smoothingDataRange, radius, 1, 0);
						float pixelFade = Clamp<float>(falloff, 0, 1);
						UINT8 voxelDamage = UINT8(pixelFade * strength * 255);
						MCVoxel pix = getTerrainPixel(ix, iy, iz);
						if (!pix.isProtected()) {
							MCVoxel pixCopy = pix;
							pix.destroy(voxelDamage);
							setTerrainPixel(ix, iy, iz, pix);
							queueMarchingCube_pixelIndex(int3(ix, iy, iz));

							for (size_t i = 0; i < (UINT8)VoxelSubType::LENGTH; i++) {
								destroyedComponents[i] += pixCopy.getComponent((VoxelSubType)i) - pix.getComponent((VoxelSubType)i);
							}
						}
					}
				}
			}
		}
	}
	Profiler::stop();

	// destroy decor
	eraseDecor_sphere(worldPos, worldRadius);
	addDiggHole(worldPos, worldRadius);
}

void MarchingCubeHandler::placeSphereAtEdge(float3 worldPos, float worldRadius, float strength, float smoothingDataRange, std::array<float, (UINT8)VoxelSubType::LENGTH>& createdComponents)
{
	Profiler::start("placeSphereAtEdge");
	float3 pos = translateWorldToDataSpace(worldPos);
	const float radius = translateWorldLengthToDataSpace(worldRadius);

	//raise destruction
	for (int iz = (int)max(0, floorf(pos.z - radius)); iz < (int)min(ceilf(pos.z + radius), m_sizeZ - 1); iz++)
	{
		for (int iy = (int)max(0, floorf(pos.y - radius)); iy < (int)min(ceilf(pos.y + radius), m_sizeY - 1); iy++)
		{
			for (int ix = (int)max(0, floorf(pos.x - radius)); ix < (int)min(ceilf(pos.x + radius), m_sizeX - 1); ix++)
			{
				float3 testAgainst = float3((float)ix, (float)iy, (float)iz);
				float length = (pos - testAgainst).Length();
				if (length < radius)
				{
					bool validDataNode = isOnEdge(int3(ix, iy, iz)) || getTerrainPixel(ix, iy, iz).getMass() > m_surfaceValue;
					if (validDataNode) {
						float falloff = Map(length, radius - smoothingDataRange, radius, 1, 0);
						float pixelFade = Clamp<float>(falloff, 0, 1);
						UINT8 voxelAdd = UINT8(pixelFade * strength * 255.f);
						MCVoxel pix = getTerrainPixel(ix, iy, iz);
						if (!pix.isProtected()) {
							MCVoxel pixCopy = pix;
							pix.place(voxelAdd, VoxelSubType::Foam);
							setTerrainPixel(ix, iy, iz, pix);
							queueMarchingCube_pixelIndex(int3(ix, iy, iz));

							for (size_t i = 0; i < (UINT8)VoxelSubType::LENGTH; i++) {
								createdComponents[i] += pix.getComponent((VoxelSubType)i) - pixCopy.getComponent((VoxelSubType)i);
							}
						}
					}
				}
			}
		}
	}
	Profiler::stop();

	// destroy decor
	eraseDecor_sphere(worldPos, worldRadius);
	addDiggHole(worldPos, worldRadius);
}

void MarchingCubeHandler::addFoamPlatform(float3 worldPos, float radius, float height, UINT8 strength)
{
	Profiler::start("addFoamPlatform");
	const float3 foamPos = translateWorldToDataSpace(worldPos);
	auto heightFalloffCalc = [this](float x) {
		return sin(x * 0.9f + 1.3f);
		};

	const float voxelLength = getScale().x / m_sizeX;
	radius /= voxelLength;
	height /= voxelLength;
	//raise destruction
	for (int iz = (int)max(0, floorf(foamPos.z - radius)); iz < (int)min(ceilf(foamPos.z + radius), m_sizeZ - 1); iz++)
	{
		for (int iy = (int)max(0, floorf(foamPos.y - 1)); iy < (int)min(ceilf(foamPos.y + height + 1), m_sizeY - 1); iy++)
		{
			const float heightDiff = abs(foamPos.y - iy);
			const float heightCoeff = 1.f - Clamp(heightDiff / height, 0.f, 1.f);
			for (int ix = (int)max(0, floorf(foamPos.x - radius)); ix < (int)min(ceilf(foamPos.x + radius), m_sizeX - 1); ix++)
			{
				float length = (foamPos - float3((float)ix, foamPos.y, (float)iz)).Length();
				if (length < radius && (foamPos.y <= iy && iy < foamPos.y + height + 1))
				{
					float falloff = (radius - length * 0.4f) / radius;
					falloff *= heightFalloffCalc(heightCoeff);
					MCVoxel v = getTerrainPixel(ix, iy, iz); // Note: foam platform ignore voxel protection
					const UINT8 oldValue = v.getComponent(VoxelSubType::Foam);
					UINT8 newValue = (UINT8)round(min((float)oldValue + (float)strength * falloff, 255.f));

					constexpr float foamThreshold = 130.f;
					if (oldValue > foamThreshold)
						continue;

					// clamp value to not get too neat surface.
					constexpr float foamMax = 180.f;

					// clamp outer radius to make more round
					//float maxValueFalloff = falloff; // might experiment with spacially modified fallof for a slightly more bumpy perimiter
					newValue = min(newValue, (UINT8)(foamMax * falloff));
					v.setComponent(VoxelSubType::Foam, newValue);

					// Check that pixel is changed before queing, to save performance.
					// Pixel might not be set to newValue due to being at full mass. Need to check the actual value set instead.
					UINT8 actualValue = v.getComponent(VoxelSubType::Foam);
					if (oldValue != actualValue)
					{
						setTerrainPixel(ix, iy, iz, v);
						queueMarchingCube_pixelIndex(int3(ix, iy, iz));
					}
				}
			}
		}
	}
	Profiler::stop();
}

float MarchingCubeHandler::getTerrainValue(float3 worldPos) const
{
	float3 pos = translateWorldToDataSpace(worldPos);
	return (float)getTerrainPixel(pos).getMass() / 255.f;
}

bool MarchingCubeHandler::isInGround(float3 worldPos) const
{
	return getTerrainValue(worldPos) > (1.f - m_surfaceValue / 255.f);
}

bool MarchingCubeHandler::isOnEdge(int3 nodeIndex) const
{
	if (getTerrainPixel(nodeIndex.x, nodeIndex.y, nodeIndex.z).getMass() <= m_surfaceValue)
	{
		for (int ix = -1; ix <= 1; ix++)
		{
			for (int iy = -1; iy <= 1; iy++)
			{
				for (int iz = -1; iz <= 1; iz++)
				{
					if (ix == 0 && iy == 0 && iz == 0)
						continue; // skip middle node
					int3 adjacentIndex = nodeIndex + int3(ix, iy, iz);
					if (adjacentIndex.x < 0 || adjacentIndex.x >= m_sizeX || adjacentIndex.y < 0 || adjacentIndex.y >= m_sizeY || adjacentIndex.z < 0 || adjacentIndex.z >= m_sizeZ)
						continue; // skip adjacent node, it is outside grid
					if (getTerrainPixel(adjacentIndex.x, adjacentIndex.y, adjacentIndex.z).getMass() > m_surfaceValue)
						return true;
				}
			}
		}
	}
	return false;
}

bool MarchingCubeHandler::isInsideEdge(int3 nodeIndex) const
{
	if (getTerrainPixel(nodeIndex.x, nodeIndex.y, nodeIndex.z).getMass() >= m_surfaceValue)
	{
		for (int ix = -1; ix <= 1; ix++)
		{
			for (int iy = -1; iy <= 1; iy++)
			{
				for (int iz = -1; iz <= 1; iz++)
				{
					if (ix == 0 && iy == 0 && iz == 0)
						continue; // skip middle node
					int3 adjacentIndex = nodeIndex + int3(ix, iy, iz);
					if (adjacentIndex.x < 0 || adjacentIndex.x >= m_sizeX || adjacentIndex.y < 0 || adjacentIndex.y >= m_sizeY || adjacentIndex.z < 0 || adjacentIndex.z >= m_sizeZ)
						continue; // skip adjacent node, it is outside grid
					if (getTerrainPixel(adjacentIndex.x, adjacentIndex.y, adjacentIndex.z).getMass() < m_surfaceValue)
						return true;
				}
			}
		}
	}
	return false;
}

bool MarchingCubeHandler::isOnEdge(float3 worldPos) const
{
	float3 localPos = translateWorldToDataSpace(worldPos);
	int3 nodePos(localPos.x, localPos.y, localPos.z);
	return isOnEdge(nodePos);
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
				size += m_mcs[ix][iy][iz].getTriangleDataSize();
			}
		}
	}
	return size * sizeof(float3) * 2;
}

float MarchingCubeHandler::getTerrainDataSize() const
{
	return (float)m_totalSize * sizeof(MCVoxel);
}

void MarchingCubeHandler::updateCubesPhysicsActive()
{
	// Gather dynamite positions
	const std::vector<std::shared_ptr<GameObject>>* dynamites = getScene()->getGameObjects(Tag::Tag_TerrainCollision);
	std::vector<float3> dynamitePositions(dynamites->size());

	for (size_t i = 0; i < dynamites->size(); i++)
		dynamitePositions[i] = dynamites->at(i)->getPosition();

	std::list<int3> newIDs;			// this frame's active IDs
	const float bombScale = 0.6f;

	float borderValues[3] = { 0.5f - (bombScale / (getScale().x / s_nrCubes)), 0.5f - (bombScale / (getScale().y / s_nrCubes)), 0.5f - (bombScale / (getScale().z / s_nrCubes)) };
	//float borderValues[3] = { 0.3 };
	// Find relevant (near bomb) marchingcubes to fill newIDs and activate
	for (size_t i = 0; i < dynamitePositions.size(); i++)
	{
		float3 pos = translateWorldToLocalSpace(dynamitePositions[i]);	// Translate to local space [0,1]
		pos *= s_nrCubes;	// identify which cube the bomb is in	[0, s_nrcubes]
		int3 id = int3((int)pos.x, (int)pos.y, (int)pos.z);
		// if outside terrain cube, skip
		if (id.minimum() < 0 || id.maximum() >= s_nrCubes)
			continue;


		newIDs.push_back(id);

		// TODO: find which cubes the bomb is near and wake them as well
		float position[3] = { pos.x, pos.y, pos.z };	// for loopability
		int3 borderIDs[3] = { int3(0,0,0) };	// offset for border cubes. Used for the corner
		bool addedBorder[3] = { false };
		for (size_t iElement = 0; iElement < 3; iElement++)
		{
			float e = position[iElement];		// [0, s_nrCubes]
			// find which side is closer
			e = fmodf(e, 1.f);			// [0, 1[
			e -= 0.5f;					// [-0.5, 0.5[
			int side = (e < 0.f) ? -1 : 1;
			// if bomb is close enough to a border
			if (abs(e) > borderValues[iElement])
			{
				int3 borderID = int3(side * (iElement == 0 ? 1 : 0), side * (iElement == 1 ? 1 : 0), side * (iElement == 2 ? 1 : 0));
				int3 newId = borderID + id;
				if (newId.minimum() < 0)
					int f = 5;
				if (0 <= newId.minimum() && newId.maximum() < s_nrCubes)
				{
					newIDs.push_back(newId);
					borderIDs[iElement] = borderID;
					addedBorder[iElement] = true;
				}
			}
		}
		int3 newId;
		// if bomb is in a corner
		if (addedBorder[0] && addedBorder[1])
		{
			newId = id + borderIDs[0] + borderIDs[1];
			if (0 <= newId.minimum() && newId.maximum() < s_nrCubes)
				newIDs.push_back(newId);
		}
		if (addedBorder[0] && addedBorder[2])
		{
			newId = id + borderIDs[0] + borderIDs[2];
			if (0 <= newId.minimum() && newId.maximum() < s_nrCubes)
				newIDs.push_back(newId);
		}
		if (addedBorder[1] && addedBorder[2])
		{
			newId = id + borderIDs[1] + borderIDs[2];
			if (0 <= newId.minimum() && newId.maximum() < s_nrCubes)
				newIDs.push_back(newId);
		}

		if (addedBorder[0] && addedBorder[1] && addedBorder[2])
		{
			newId = id + borderIDs[0] + borderIDs[1] + borderIDs[2];
			if (0 <= newId.minimum() && newId.maximum() < s_nrCubes)
				newIDs.push_back(newId);
		}
	}

	// cull bad ids
	//std::list<int3> culledIDs = std::remove_if(newIDs.begin(), newIDs.end(), [](int3 el) {return true; });

	// try to activate simulation on cubes in newIDs
	for (int3 id : newIDs)
	{
		m_mcs[id.x][id.y][id.z].setPhysicsActive(true);
	}

	// remove all elements in newIDs from oldIDs
	for (int3 id : newIDs)
	{
		m_oldIDs.remove(id);
	}

	// deactivate simulation on the remaining marching cubes.
	for (int3 id : m_oldIDs)
	{
		m_mcs[id.x][id.y][id.z].setPhysicsActive(false);
	}

	m_oldIDs = newIDs;
}

float MarchingCubeHandler::getScannerCooldown() const
{
	return m_scannerCooldown / m_scannerMaxCooldown; // normalized cooldown
}

bool MarchingCubeHandler::isScannerActive() const
{
	return m_scanningState != ScannerState::Scan_Inactive;
}

bool MarchingCubeHandler::isWaitingForScannerCooldown() const
{
	return m_waitForCooldown;
}

void MarchingCubeHandler::setScannerPowerupState(bool state)
{
	m_scannerUnlimitedCooldown = state;
	m_scannerCooldown = 0.f;
	m_scannerMaxDistance = (state ? m_scannerPowerupMaxDistance : m_scannerBaseMaxDistance);
}

void MarchingCubeHandler::relayColorToGraphics()
{
	float4 color;
	float height = getScale().y;
	float cameraHeight = Graphics::getInstance()->getActiveCamera().getPosition().y;
	/*float portion = cameraHeight / height;
	portion = Clamp(portion * 4, 0.f, 3.99f);

	int index = 3 - (int)portion;
	float rest = 1 - fmodf(portion, 1);*/

	//if (rest < 0.8f || index == 3)
	//	color = m_terrainColorData.colorCeil[index];
	//else
	//{
	//	color = Lerp(m_terrainColorData.colorCeil[index], m_terrainColorData.colorCeil[index + 1], Map(rest, 0.8f, 1.f, 0.f, 1.f));
	//}
	//color = float4(1, 0, 1, 0);
	color = float4(1, 0, 1, 0);
	Graphics::getInstance()->setFogColor(float3(color.x, color.y, color.z));
}

bool MarchingCubeHandler::findWalkablePosInArea(float3 worldPosition, float worldRadius, float angleThreshold, float3& walkablePos)
{
	float3 pos = translateWorldToDataSpace(worldPosition);
	float3 dataSizes((float)m_sizeX, (float)m_sizeY, (float)m_sizeZ);

	float voxelLength = getScale().x / m_sizeX;
	float radius = worldRadius / voxelLength;

	// find walkable foamPos
	float closestDistSquared = -1;
	bool foundPos = false;
	for (int iz = (int)max(0, floorf(pos.z - radius)); iz < (int)min(ceilf(pos.z + radius), m_sizeZ - 1); iz++)
	{
		for (int iy = (int)max(0, floorf(pos.y - radius)); iy < (int)min(ceilf(pos.y + radius), m_sizeY - 1); iy++)
		{
			for (int ix = (int)max(0, floorf(pos.x - radius)); ix < (int)min(ceilf(pos.x + radius), m_sizeX - 1); ix++)
			{
				float length = (pos - float3((float)ix, (float)iy, (float)iz)).Length();
				if (length < radius)
				{
					int3 pixelIdx(ix, iy, iz);
					if (isOnEdge(pixelIdx)) {
						float3 rayPos = float3((float)ix, (float)iy, (float)iz) / dataSizes; // to local space
						float3 rayDir = float3::Down;
						float rayDist = 1.f / m_sizeX;
						float3 intersectPos, intersectNormal;
						if (shortRaycast_localSpace(rayPos, rayDir, rayDist, intersectPos, intersectNormal)) {
							float3 pos = translateLocalToWorldSpace(intersectPos);
							float distSquared = (pos - worldPosition).LengthSquared();
							if (closestDistSquared == -1 || distSquared < closestDistSquared) {
								foundPos = true;
								walkablePos = pos;
								closestDistSquared = distSquared;
							}
						}
					}
				}
			}
		}
	}
	return foundPos;
}

float MarchingCubeHandler::getAvgNormTerrainValueInArea(float3 worldPos, float worldRadius)
{
	float3 pos = translateWorldToDataSpace(worldPos);
	int3 dataStride(m_sizeX / s_nrCubes, m_sizeY / s_nrCubes, m_sizeZ / s_nrCubes);

	float voxelLength = getScale().x / m_sizeX;
	float radius = worldRadius / voxelLength;

	// collect average node value in area
	float avgNodeValue = 0;
	int nodeSamples = 0;
	for (int iz = (int)max(0, floorf(pos.z - radius)); iz < (int)min(ceilf(pos.z + radius), m_sizeZ - 1); iz++)
	{
		for (int iy = (int)max(0, floorf(pos.y - radius)); iy < (int)min(ceilf(pos.y + radius), m_sizeY - 1); iy++)
		{
			for (int ix = (int)max(0, floorf(pos.x - radius)); ix < (int)min(ceilf(pos.x + radius), m_sizeX - 1); ix++)
			{
				float length = (pos - float3((float)ix, (float)iy, (float)iz)).Length();
				if (length < radius)
				{
					float terrainMass = (float)getTerrainPixel(ix, iy, iz).getMass() / 255.f; // 0 = no terrain, 1 = full terrain
					avgNodeValue += terrainMass;
					nodeSamples++;
				}
			}
		}
	}
	if (nodeSamples == 0)
		return 0; // no samples, assume no terrain.
	else
		return avgNodeValue / nodeSamples;
}

MarchingCubeHandler::CubeRayCastInfo MarchingCubeHandler::getRayCastInfo() const
{
	return m_rayInfo;
}

float MarchingCubeHandler::measureWallThickness(float3 point1, float3 point2)
{
	float3 rayDir = float3(point2 - point1);
	float distance1 = rayDir.Length(), distance2 = rayDir.Length();
	rayDir.Normalize();
	float3 intersectionPos1, intersectionNormal1, intersectionPos2, intersectionNormal2;

	raycast(point1, rayDir, distance1, intersectionPos1, intersectionNormal1);
	raycast(point2, -rayDir, distance2, intersectionPos2, intersectionNormal2);
	float3 wallThickness = intersectionPos2 - intersectionPos1;

	return wallThickness.Length();
}
