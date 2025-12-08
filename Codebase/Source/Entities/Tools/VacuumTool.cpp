#include "pch.h"
#include "VacuumTool.h"
#include "Scene.h"
#include "Controls.h"
#include "Localization.h"

#include "Mineral.h"
#include "MineralShard.h"
#include "Powerup.h"
#include "DecorationObject.h"

void VacuumTool::onInitilization()
{
	MeleeTool::onInitilization();

	// update loadout quick view with info
	SupplyLoadoutQuickViewEvent event;
	event.toolType = SupplyLoadoutQuickViewEvent::MeleeTool;
	event.toolName = Localization::getWString(L"ui.tools.pickaxe");
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo{
		L"pickaxe.svg",
			L"Suck Terrain", // TODO Localize
			(int)Controls::ControlFunction::PRIMARY,
			L"Vacuum terrain infront of you." // TODO Localize
		});
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo{
		L"pickaxe.svg",
			L"Spit Terrain", // TODO Localize
			(int)Controls::ControlFunction::PRIMARY_SPECIAL,
			L"Build terrain on front of you." // TODO Localize
		});
	event.dispatch();

	m_suckEffect = getScene()->createGameObject<ParticleSystem>();
	m_suckEffect->loadPreset("vacuumSuck");
}

float4x4 VacuumTool::getDrawTransform(DrawableAnimation& player)
{
	float4x4 boneMatrix = player.getBoneMatrix(49);
	float4x4 toolMatrix = boneMatrix;

	return toolMatrix;
}

VacuumTool::VacuumTool()
	: MeleeTool(MeleeToolType::Vacuum)
{
	MeleeToolSettings toolSettings;
	//toolSettings.sweepHitSphereRadius = 0.2f; // sweep sphere radius
	//toolSettings.sweepOffset = 0.05f; // sweep offset from origin position
	//toolSettings.sweepRange = 0.6f; // sweep distance
	//toolSettings.damage = 30.f; // damage per hit
	//toolSettings.hitRange = 0.84f; // max raycast distance (used when raycasting against bugs)
	//toolSettings.digRadius = 0.4f; // terrain destruction radius
	//toolSettings.knockbackStrength = 2.f;
	MeleeTool::setStats(toolSettings);
}

void VacuumTool::setState(State state)
{
	m_state = state;
}

void VacuumTool::_draw(const float4x4& matrix)
{
	float4x4 toolMatrix = getDrawTransform(getScene()->getPlayer().getAnimatedCharacter());
	toolMatrix *= float4x4::CreateScale(0.05f);
	Color color;
	switch (m_state)
	{
	case VacuumTool::State::Idle:
		color = Color(float3::One);
		break;
	case VacuumTool::State::Sucking:
		color = Color(float3(1, 0, 0));
		break;
	case VacuumTool::State::Spitting:
		color = Color(float3(0, 1, 0));
		break;
	}

	Graphics::getInstance()->debugDraw_model("sphere.fbx", toolMatrix, color);
}

void VacuumTool::_update(float dt)
{
	if (ImGui::Begin("Vacuum Properties")) {
		ImGui::SliderFloat("Dig Range", &m_digRange, 0.f, 5.f);
		ImGui::SliderFloat("Dig Radius", &m_digRadius, 0.f, 4.f);
		ImGui::SliderFloat("Dig Strength", &m_digStrength, 0.f, 1.f);
		ImGui::SliderFloat("Build Range", &m_buildRange, 0.f, 5.f);
		ImGui::SliderFloat("Build Radius", &m_buildRadius, 0.f, 4.f);
		ImGui::SliderFloat("Build Strength", &m_buildStrength, 0.f, 1.f);
	}
	ImGui::End();

	if (!getScene())
		return;
	Scene& scene = *getScene();
	MarchingCubeHandler& mc = *scene.m_mc;

	switch (m_state)
	{
	case VacuumTool::State::Idle: {
		m_cycleTimer = 0.f;
	} break;
	case VacuumTool::State::Sucking: {
		m_cycleTimer += dt;
		if (m_cycleTimer > m_cycleDuration) {
			m_cycleTimer -= m_cycleDuration;
			// suck terrain
			float3 rayPos = getPosition();
			float3 rayDir = getForward();
			float rayDist = m_digRange;
			float3 intersectPos, intersectNormal;
			if (mc.raycast(rayPos, rayDir, rayDist, intersectPos, intersectNormal)) {
				float eventDamage = 1.f;

				// syncing
				Event_TerrainDestruction event;
				event.position = intersectPos;
				event.radius = m_digRadius;
				event.smoothingDataRange = 1.f;
				event.destructionCause = (UINT8)NetShared::TerrainDestructionCause::DamageTerrain;
				//event.dispatch();
				Network::getInstance()->syncTerrainDestruction(event.position, event.radius, event.smoothingDataRange, (NetShared::TerrainDestructionCause)event.destructionCause);

				// terrain destruction
				std::array<float, (UINT8)VoxelSubType::LENGTH> terrainComponents = { 0.f };
				mc.damageSphereAtEdge(event.position, event.radius, m_digStrength, event.smoothingDataRange, terrainComponents);

				// storage
				float3 voxelSize = mc.getVoxelSize();
				float voxelVolume = voxelSize.x * voxelSize.y * voxelSize.z;
				float terrainVolume = 0.f;
				for ( float componentValue : terrainComponents)
					terrainVolume += voxelVolume * componentValue / 255.f;
				m_storageCurrent = Clamp<float>(m_storageCurrent + terrainVolume, 0.f, m_storageCapacity);
				ErrorLogger::log("Storage: " + std::to_string(m_storageCurrent) + "/" + std::to_string(m_storageCapacity));

				// spawn shards
				float mineralUnits = terrainVolume * MINERALS_PER_VOLUME_UNIT;
				int mineralValue = (int)round(mineralUnits);
				if (mineralValue != 0) {
					// Spawn Shards
					int shardsToSpawn = mineralValue;
					for (size_t i = 0; i < shardsToSpawn; i++)
					{
						// spawn mineral shard
						Transformation shardTransform;
						shardTransform.setPosition(event.position);
						shardTransform.lookTo(float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1)));
						shardTransform.setScale(float3(1.f) * 1.5f);
						std::shared_ptr<GameObject> object = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_Shard, shardTransform.getPosition(), shardTransform.getRotation(), shardTransform.getScale());
						MineralShard* shardPtr = static_cast<MineralShard*>(object.get());
						float3 color = Mineral::s_mineralColors[rand() % Mineral::s_mineralColors.size()];
						std::string particleMeshName = Mineral::s_mineralParticles[rand() % Mineral::s_mineralParticles.size()];
						shardPtr->init(particleMeshName, color);
						float3 force = float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1));
						force.Normalize();
						force *= 2.f;
						shardPtr->addForce(force);
					}
				}

				// wake up mineral shards
				const std::vector<std::shared_ptr<MineralShard>>& shards = *scene.getGameObjects<MineralShard>();
				for (size_t i = 0; i < shards.size(); i++)
				{
					float3 toShard = shards[i]->getPosition() - event.position;
					float distance = toShard.Length();
					toShard.Normalize();
					if (distance < event.radius * 2.f) {
						shards[i]->wakeUp();
					}
				}

				// Damage Minerals
				float mineralExplosionErrorPadding = 0.02f + 0.1f; // reduces range of explosion to reduce issues regarding mineralshards spawning outside of terrain
				const std::vector<std::shared_ptr<Mineral>>* minerals = scene.getGameObjects<Mineral>();
				for (int m = 0; m < minerals->size(); m++)
				{
					float bombDistanceToMineral = DirectX::SimpleMath::Vector3::Distance(minerals->at(m)->getPosition(), event.position);
					if (bombDistanceToMineral <= event.radius - mineralExplosionErrorPadding)
					{
						minerals->at(m)->takeDamage(eventDamage, CLIENT_ID_NULL);
					}
				}

				// Damage Powerup Geodes
				const std::vector<std::shared_ptr<PowerupBox>>* powerupBoxes = scene.getGameObjects<PowerupBox>();
				for (int m = 0; m < powerupBoxes->size(); m++)
				{
					float bombDistanceToMineral = DirectX::SimpleMath::Vector3::Distance(powerupBoxes->at(m)->getPosition(), event.position);
					if (bombDistanceToMineral <= event.radius)
					{
						powerupBoxes->at(m)->takeDamage(eventDamage);
					}
				}

				// Destroy decor
				const std::vector<std::shared_ptr<DecorationObject>>* decor = scene.getGameObjects<DecorationObject>();
				for (int m = 0; m < decor->size(); m++)
				{
					float bombDistanceToMineral = DirectX::SimpleMath::Vector3::Distance(decor->at(m)->getPosition(), event.position);
					if (bombDistanceToMineral <= event.radius)
					{
						decor->at(m)->takeDamage(true);
					}
				}
			}

			m_suckEffect->burst();
		}
	} break;
	case VacuumTool::State::Spitting: {
		m_cycleTimer += dt;
		if (m_cycleTimer > m_cycleDuration) {
			m_cycleTimer -= m_cycleDuration;
			// spit terrain
			float3 rayPos = getPosition();
			float3 rayDir = getForward();
			float rayDist = m_buildRange;
			float3 intersectPos, intersectNormal;
			if (mc.raycast(rayPos, rayDir, rayDist, intersectPos, intersectNormal)) {

				// syncing
				Event_TerrainDestruction event;
				event.position = intersectPos;
				event.radius = m_buildRadius;
				event.smoothingDataRange = 1.f;
				event.destructionCause = (UINT8)NetShared::TerrainDestructionCause::PlaceTerrain;
				//event.dispatch();
				Network::getInstance()->syncTerrainDestruction(event.position, event.radius, event.smoothingDataRange, (NetShared::TerrainDestructionCause)event.destructionCause);

				// Place terrain
				std::array<float, (UINT8)VoxelSubType::LENGTH> terrainComponents = { 0.f };
				mc.placeSphereAtEdge(event.position, event.radius, m_buildStrength, event.smoothingDataRange, terrainComponents);

				// storage
				float3 voxelSize = mc.getVoxelSize();
				float voxelVolume = voxelSize.x * voxelSize.y * voxelSize.z;
				float terrainVolume = 0.f;
				for (float componentValue : terrainComponents)
					terrainVolume += voxelVolume * componentValue / 255.f;
				m_storageCurrent = Clamp<float>(m_storageCurrent - terrainVolume, 0.f, m_storageCapacity);
				ErrorLogger::log("Storage: " + std::to_string(m_storageCurrent) + "/" + std::to_string(m_storageCapacity));

				// Destroy decor
				const std::vector<std::shared_ptr<DecorationObject>>* decor = scene.getGameObjects<DecorationObject>();
				for (int m = 0; m < decor->size(); m++)
				{
					float bombDistanceToMineral = DirectX::SimpleMath::Vector3::Distance(decor->at(m)->getPosition(), event.position);
					if (bombDistanceToMineral <= event.radius)
					{
						decor->at(m)->takeDamage(true);
					}
				}
			}
		}
	} break;
	}

	m_suckEffect->setPosition(getPosition() + getForward() * 1.f);
	m_suckEffect->getCache(0)->getDescription().orbitOrigin = getPosition();
}

void VacuumTool::onEquipped()
{
}

void VacuumTool::onUnequipped()
{
	setState(State::Idle);
}

bool VacuumTool::isActive() const
{
	return m_state != State::Idle;
}

void VacuumTool::updateInteraction(float dt)
{
	if (Controls::controlDown(Controls::PRIMARY)) {
		setState(State::Sucking);
	}
	else if (Controls::controlDown(Controls::PRIMARY_SPECIAL) && m_storageCurrent > 0.f) {
		setState(State::Spitting);
	}
	else {
		setState(State::Idle);
	}
}

void VacuumTool::reset()
{
}
