#include "pch.h"
#include "Scene.h"
#include "Physics.h"
#include "MeleeTool.h"

#include "Color.h"
#include "ImpenetrableBox.h"
#include "DecorationObject.h"
#include "Worm.h"
#include "BotPlayer.h"
#include "EnemyPlayer.h"
#include "Mineral.h"
#include "Controls.h"

// Tools
#include "PickaxeTool.h"
#include "ShovelTool.h"
#include "DrillTool.h"
#include "UpgradablePickaxeTool.h"

void MeleeTool::update(float dt)
{
	GameObject::update(dt);
	if (isEquipped() &&
		IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE) // not in menu
	{
		updateInteraction(dt);
	}
}

physx::PxSweepBuffer MeleeTool::hitscanSphere(const MeleeToolSettings& stats, FilterGroups queryFilterGroup_forSweeps)
{
	physx::PxScene* scene = Physics::get()->getScene();

	bool hit;

	physx::PxSweepHit hitBuffer[1];
	physx::PxSweepBuffer sweepHit(hitBuffer, 1);
	physx::PxSphereGeometry sweepSphere(stats.sweepHitSphereRadius);
	float3 pos = getPosition();
	float3 dir = getForward();
	float offset = stats.sweepOffset;
	float3 offsetPos = pos + (dir * offset);
	physx::PxTransform startPos(physx::PxVec3(offsetPos.x, offsetPos.y, offsetPos.z));
	physx::PxVec3 direction(dir.x, dir.y, dir.z);
	float range = stats.sweepRange;
	physx::PxQueryFilterData queryFilterData(physx::PxFilterData(0, queryFilterGroup_forSweeps, 0, 0), physx::PxQueryFlag::eDYNAMIC | physx::PxQueryFlag::eSTATIC | physx::PxQueryFlag::ePOSTFILTER | physx::PxQueryFlag::ePREFILTER);
	hit = scene->sweep(sweepSphere, startPos, direction, range, sweepHit, physx::PxHitFlag::eDEFAULT, queryFilterData, this);

	return sweepHit;
}

bool MeleeTool::handleSweep(GameObject* gobj, bool onlyCheck)
{
	float hitAnything = true;
	GameObject* temp = reinterpret_cast<GameObject*>(gobj);
	if (temp->getClassID() == Identifier::GetClassID<EnemyPlayer>())
	{
		EnemyPlayer* tempEnemy = (EnemyPlayer*)temp;
		if (!onlyCheck) {
			// Deal damage
			float toolDamage = getStats().damage;
			float toolKnockback = getStats().knockbackStrength;
			float3 knockbackDir = Normalize(tempEnemy->getPosition() - this->getPosition());
			tempEnemy->dealDamage(toolDamage, Network::getInstance()->getClientId(), NetShared::DamageType::Pickaxe, knockbackDir * toolKnockback);
			// Play hit sound
			m_sound_hitmarker.play();
			m_sound_hit_soft.setPosition(getPosition());
			m_sound_hit_soft.play();

			GP::getInstance()->startMineralVibration(); // Better than no vibration
		}
	}
	else if (temp->getClassID() == Identifier::GetClassID<BotPlayer>())
	{
		BotPlayer* tempBot = (BotPlayer*)temp;
		if (!onlyCheck) {
			// Deal damage
			float toolDamage = getStats().damage;
			float toolKnockback = getStats().knockbackStrength;
			float3 knockbackDir = Normalize(tempBot->getBodyPosition() - this->getPosition());
			tempBot->dealDamage(toolDamage, Network::getInstance()->getClientId(), NetShared::DamageType::Pickaxe, knockbackDir * toolKnockback);
			// Play hit sound
			m_sound_hitmarker.play();
			m_sound_hit_soft.setPosition(getPosition());
			m_sound_hit_soft.play();

			GP::getInstance()->startMineralVibration(); // Better than no vibration
		}
	}
	else if (temp->getClassID() == Identifier::GetClassID<Mineral>()) {
		Mineral* mineralPtr = (Mineral*)temp;
		if (!onlyCheck) {
			// damage mineral and gain score
			mineralPtr->takeDamage(getStats().mineralDamage, Network::getInstance()->getClientId());
			// Plat hit sound
			m_sound_hit_hard.setPosition(getPosition());
			m_sound_hit_hard.play();
			//Hit mineral event
			HitMineralEvent event;
			event.dispatch();

			GP::getInstance()->startMineralVibration();
		}
	}
	else {
		hitAnything = false;
	}
	return hitAnything;
}

bool MeleeTool::pickaxeDestroyTerrain(bool onlyCheck)
{
	AudioController* ac = AudioController::getInstance();
	Scene* scene = SceneItem::getScene();

	// Set destruction data
	const MeleeToolSettings& toolParams = getStats();
	const float maxRayDist = toolParams.hitRange;
	const float destructionRadius = toolParams.digRadius;
	const VoxelBitMask voxelMask = toolParams.voxelDestroyMask;

	// raycast variables
	const float3 rayPoint = getPosition();
	const float3 rayDirection = getForward();
	float rayDistance = maxRayDist;
	float3 intersectionPoint, intersectionNormal;

	// Closest ray cast variables
	enum class HitType {
		None,
		Terrain,
		Border
	};
	HitType closestType = HitType::None;
	float closestDistance = -1;

	// raycast borders
	const std::vector<std::shared_ptr<ImpenetrableBox>>& borders = *scene->getGameObjects<ImpenetrableBox>();
	for (size_t i = 0; i < borders.size(); i++)
	{
		if (borders[i]->raycast(rayPoint, rayDirection, rayDistance, intersectionPoint, intersectionNormal))
		{
			if (closestDistance == -1 || rayDistance < closestDistance)
			{
				closestDistance = rayDistance;
				closestType = HitType::Border;
			}
		}
	}

	// If player is hitting the terrain
	if (scene->m_mc->raycast(rayPoint, rayDirection, rayDistance, intersectionPoint, intersectionNormal))
	{
		if (closestDistance == -1 || rayDistance < closestDistance)
		{
			closestDistance = rayDistance;
			closestType = HitType::Terrain;
		}
	}

	// do behavior depending on closest raycast
	bool hitAnything = true;
	switch (closestType)
	{
	case HitType::Terrain: // terrain
	{
		if (!onlyCheck) {
			m_sound_dig.setPosition(getPosition());
			m_sound_dig.play();
			m_sound_terrainPickaxeHit.setPosition(intersectionPoint);
			m_sound_terrainPickaxeHit.play();

			//GamePad vibration
			GP::getInstance()->startDigVibration();

			// Destroy terrain and do hit effect
			VoxelDestruction destruction = getScene()->m_mc->damageSphere_synced(intersectionPoint, destructionRadius, 0.5f, voxelMask);

			// Mineral collection
			float3 voxelSize = scene->m_mc->getVoxelSize();
			float voxelVolume = voxelSize.x * voxelSize.y * voxelSize.z;
			float mineralVolumeDestruction = voxelVolume * destruction[(UINT8)VoxelSubType::Mineral] / 255.f;
			m_mineralCollection += mineralVolumeDestruction * m_mineralsPerVolumeUnit;
			int mineralValue = (int)floor(m_mineralCollection);
			if (mineralValue != 0) {
				m_mineralCollection -= mineralValue;
				scene->m_player->giveBagScore(mineralValue);
			}

			// log destruction for userStats
			float totalDestruction = 0.f;
			for (size_t i = 0; i < (UINT8)VoxelSubType::LENGTH; i++)
				totalDestruction += voxelVolume * destruction[(UINT8)i] / 255.f;
			Network::getInstance()->getStatsManager().userStat_incrementTerrainDestroyedMelee(totalDestruction);

			{ // Particles
				std::shared_ptr<ParticleSystem> particleSystem = getScene()->createGameObject<ParticleSystem>();
				particleSystem->loadPreset("digging");
				particleSystem->markForDeletion();
				float3 sampledColor = getScene()->m_mc->sampleTerrainColor(intersectionPoint);
				float3 terrainHSV = rgb2hsv(sampledColor);
				if (particleSystem->getCacheCount() > 0) {
					std::vector<float3>& particleColors = particleSystem->getCache(0)->getDescription().colors;
					particleColors.clear();
					particleColors.push_back(hsv2rgb(terrainHSV * float3(1, 1, 1)));
					particleColors.push_back(hsv2rgb(terrainHSV * float3(1, 1, 1.2f)));
					particleColors.push_back(hsv2rgb(terrainHSV * float3(1, 1, 0.8f)));
					particleSystem->setPosition(intersectionPoint);
					particleSystem->burst();
				}
			}

			// Destroy decorations
			const std::vector<std::shared_ptr<DecorationObject>>* decors = scene->getGameObjects<DecorationObject>();
			for (auto decor : *decors)
			{
				const float dist = DirectX::SimpleMath::Vector3::Distance(decor->getPosition(), intersectionPoint);
				if (dist <= destructionRadius)
				{
					decor->takeDamage(true);
				}
			}
		}
		break;
	}
	case HitType::Border: // border
	{
		if (onlyCheck) {
			m_sound_hitIndestructable.setPosition(intersectionPoint);
			m_sound_hitIndestructable.play();
		}
		break;
	}
	default:
		hitAnything = false;
		break;
	}
	return hitAnything;
}

bool MeleeTool::raycastForHitables(bool onlyCheck)
{
	Camera& camera = Graphics::getInstance()->getActiveCamera();
	float3 pos = camera.getPosition();
	float3 dir = camera.getForward();

	float distance = 1.84f;
	float3 intersectionPos;
	float3 intersectionNorm;

	bool objectHit = false;

	Scene* scene = SceneItem::getScene();
	const std::vector<std::shared_ptr<PowerupBox>>* boxes = scene->getGameObjects<PowerupBox>();
	for (size_t i = 0; i < boxes->size(); i++)
	{
		bool hit = boxes->at(i)->raycast(pos, dir, distance, intersectionPos, intersectionNorm);
		if (hit)
		{
			objectHit = true;
			if (!onlyCheck) {
				boxes->at(i)->takeDamage(getStats().mineralDamage);
				m_sound_hit_hard.setPosition(getPosition());
				m_sound_hit_hard.play();

				GP::getInstance()->startMineralVibration();
			}
		}
	}

	// Decor
	const std::vector<std::shared_ptr<DecorationObject>>* decor = scene->getGameObjects<DecorationObject>();
	for (size_t i = 0; i < decor->size(); i++)
	{
		bool hit = decor->at(i)->raycast(pos, dir, distance, intersectionPos, intersectionNorm);
		if (hit)
		{
			objectHit = true;
			if (!onlyCheck) {
				int decorId = -1;

				decor->at(i)->takeDamage(false);
				m_sound_hit_soft.setPosition(getPosition());
				m_sound_hit_soft.play();

				GP::getInstance()->startMineralVibration();
			}
		}
	}

	return objectHit;
}

bool MeleeTool::sweepForEnemyPlayers(bool onlyCheck)
{
	bool hitAnything = false;
	physx::PxSweepBuffer hitInfo = hitscanSphere(getStats(), FilterGroups::GROUP0);
	if (hitInfo.hasAnyHits())// If anything was hit
	{
		for (unsigned int i = 0; i < hitInfo.getNbTouches(); i++) //Go through all the hits
		{
			const physx::PxSweepHit& sweepHit = hitInfo.getTouch(i);
			auto* actor = sweepHit.actor; //Maybe we can skip this check and only check if userdata is nullptr
			if (actor != nullptr)
			{
				void* data = actor->userData;
				if (data != nullptr) // If nullptr, actor is not a gameObjet
				{
					GameObject* temp = reinterpret_cast<GameObject*>(data);
					if (temp->isPhysicsActive() && handleSweep(temp, onlyCheck)) {
						hitAnything = true;
						break;
					}
				}
			}
		}
	}
	return hitAnything;
}

bool MeleeTool::sweepForMinerals(bool onlyCheck)
{
	bool hitAnything = false;
	MeleeToolSettings stats = getStats();
	float radius = 0.05f;
	stats.sweepRange += stats.sweepHitSphereRadius - radius; // compensate for reduction in radius and increase range.
	stats.sweepHitSphereRadius = radius; // radius is too massive for hitting minerals. Good for enemies, bad for minerals. 
	physx::PxSweepBuffer hitInfo = hitscanSphere(stats, FilterGroups::GROUP1);
	if (hitInfo.hasAnyHits())// If anything was hit
	{
		for (unsigned int i = 0; i < hitInfo.getNbTouches(); i++) //Go through all the hits
		{
			const physx::PxSweepHit& sweepHit = hitInfo.getTouch(i);
			auto* actor = sweepHit.actor; //Maybe we can skip this check and only check if userdata is nullptr
			if (actor != nullptr)
			{
				void* data = actor->userData;
				if (data != nullptr) // If nullptr, actor is not a gameObjet
				{
					GameObject* temp = reinterpret_cast<GameObject*>(data);
					if (handleSweep(temp, onlyCheck)) {
						hitAnything = true;
						break;
					}
				}
			}
		}
	}
	return hitAnything;
}

bool MeleeTool::damageRayWorms(bool onlyCheck)
{
	bool anyHits = false;

	float3 pos = getPosition();
	float3 dir = getForward();

	Scene* scene = SceneItem::getScene();
	const std::vector<std::shared_ptr<Worm>>& worms = *scene->getGameObjects<Worm>();
	for (size_t i = 0; i < worms.size(); i++)
	{
		float distance = getStats().hitRange; // pickaxe range
		float3 iPos, iNorm;
		if (onlyCheck) {
			float damage = 0.f; // no damage
			anyHits |= worms[i]->damageRay(pos, dir, distance, iPos, iNorm, damage, Network::getInstance()->getClientId());
		}
		else {
			anyHits |= worms[i]->damageRay(pos, dir, distance, iPos, iNorm, getStats().damage, Network::getInstance()->getClientId());

			if (anyHits)
			{
				m_sound_hit_soft.setPosition(getPosition());
				m_sound_hit_soft.play();
			}
		}
	}
	return anyHits;
}

bool MeleeTool::hitWorld(bool onlyCheck)
{
	bool hit = false;
	if (onlyCheck) {
		//Do a raycast to identify if minerals was hit
		if (!hit)
			hit |= raycastForHitables(onlyCheck);
		//Do a sweep for enemy hit detection
		if (!hit)
			hit |= sweepForEnemyPlayers(onlyCheck);
		//Do a sweep for mineral hit detection
		if (!hit)
			hit |= sweepForMinerals(onlyCheck);
		// damage worms
		if (!hit)
			hit |= damageRayWorms(onlyCheck);
		// destroy terrain
		if (!hit)
			hit |= pickaxeDestroyTerrain(onlyCheck);
	}
	else {
		//Do a raycast to identify if minerals was hit
		hit |= raycastForHitables(onlyCheck);

		//Do a sweep for enemy hit detection
		hit |= sweepForEnemyPlayers(onlyCheck);

		//Do a sweep for mineral hit detection
		hit |= sweepForMinerals(onlyCheck);

		// damage worms
		hit |= damageRayWorms(onlyCheck);

		// destroy terrain
		if (!hit)
			hit |= pickaxeDestroyTerrain(onlyCheck);
	}

	return hit;
}

physx::PxQueryHitType::Enum MeleeTool::preFilter(const physx::PxFilterData& filterData, const physx::PxShape* shape, const physx::PxRigidActor* actor, physx::PxHitFlags& queryFlags)
{
	physx::PxFilterData targetFilterData = shape->getQueryFilterData();
	if (filterData.word0 & targetFilterData.word0 ||
		filterData.word1 & targetFilterData.word1 ||
		filterData.word2 & targetFilterData.word2 ||
		filterData.word3 & targetFilterData.word3)
		return physx::PxQueryHitType::Enum::eTOUCH;
	else
		return physx::PxQueryHitType::Enum::eNONE;

	return physx::PxQueryHitType::Enum::eBLOCK; // Default
}

physx::PxQueryHitType::Enum MeleeTool::postFilter(const physx::PxFilterData& filterData, const physx::PxQueryHit& hit)
{
	physx::PxFilterData targetFilterData = hit.shape->getQueryFilterData();
	if (filterData.word0 & targetFilterData.word0 ||
		filterData.word1 & targetFilterData.word1 ||
		filterData.word2 & targetFilterData.word2 ||
		filterData.word3 & targetFilterData.word3)
		return physx::PxQueryHitType::Enum::eTOUCH;
	else
		return physx::PxQueryHitType::Enum::eNONE;

	return physx::PxQueryHitType::Enum::eBLOCK; // Default
}

DirectX::BoundingBox MeleeTool::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void MeleeTool::setStats(const MeleeToolSettings& settings)
{
	m_toolSettings = settings;
}

const MeleeToolSettings& MeleeTool::getStats() const
{
	return m_toolSettings;
}

bool MeleeTool::isEquipped() const
{
	return m_isEquipped;
}

void MeleeTool::setEquipped(bool equipped)
{
	if (m_isEquipped != equipped) {
		m_isEquipped = equipped;
		if (m_isEquipped)
			onEquipped();
		else
			onUnequipped();
	}
}

MeleeToolType MeleeTool::getToolType() const
{
	return m_toolType;
}

void MeleeTool::onInitilization()
{
	m_diggingParticles = SceneItem::getScene()->createGameObject<ParticleSystem>();
	m_diggingParticles->loadPreset("digging");

	m_sound_hitmarker.setSound("hitmarker");
	m_sound_hitIndestructable.setSound("hitIndestructable");

	m_sound_terrainPickaxeHit.setSound("hitRock");

	switch (m_toolType)
	{
	case MeleeToolType::Pickaxe:
		m_sound_hit_hard.setSound("pickaxeHitHard");
		m_sound_hit_soft.setSound("pickaxeHitSoft");
		m_sound_dig.setSound("pickaxeHitHard");
		break;
	case MeleeToolType::Shovel:
		m_sound_hit_hard.setSound("shovelHitHard");
		m_sound_hit_soft.setSound("shovelHitSoft");
		m_sound_dig.setSound("shovelDig");
		break;
	default:
		m_sound_hit_hard.setSound("silence");
		m_sound_hit_soft.setSound("silence");
		m_sound_dig.setSound("silence");
		break;
	}

}

MeleeTool::MeleeTool(MeleeToolType toolType)
	: GameObject(Identifier::GetClassID<MeleeTool>(), PhysicsType::Static),
	m_toolType(toolType)
{
	m_mineralsPerVolumeUnit = MINERALS_PER_VOLUME_UNIT;
}

std::unique_ptr<MeleeTool> CreateMeleeTool(MeleeToolType toolType)
{
	std::unique_ptr<MeleeTool> toolPtr;
	switch (toolType)
	{
	default:
		ErrorLogger::logWarning("Melee Tool (" + std::to_string((UINT8)toolType) + ") not implemented!");
		break;
	case MeleeToolType::Pickaxe:
		toolPtr = std::make_unique<PickaxeTool>();
		break;
	case MeleeToolType::Shovel:
		toolPtr = std::make_unique<ShovelTool>();
		break;
	case MeleeToolType::Drill:
		toolPtr = std::make_unique<DrillTool>();
		break;
	case MeleeToolType::UpgradablePickaxe:
		toolPtr = std::make_unique<UpgradablePickaxeTool>();
		break;
	}

	return toolPtr;
}
