#include "pch.h"
#include "Dynamite.h"
#include "Graphics.h"
#include "Profiler.h"
#include "Physics.h"
#include "Scene.h"
#include "MineralDrop.h"
#include "GamePadHandler.h"
#include "MineralShard.h"
#include "Powerup.h"
#include "Worm.h"
#include "DecorationObject.h"
#include "BotPlayer.h"
#include "Mineral.h"

void Dynamite::setHeld(bool held)
{
	m_held = held;

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::IsHeld, NetworkMessageDestination::Clients);
		msg << held;
		msg.send();
	}
}

Dynamite::Dynamite() : GameObject(Identifier::GetClassID<Dynamite>(), PhysicsType::Dynamic)
{
	InitPhysics();

	m_explosionParticles = nullptr;

	m_ignited = false;
	m_haveExploded = false;
	m_held = false;
	m_flashingWarningColor = false;
	m_detonationCountDown = 0.0;
	m_detonationTime = 0.0;
	m_flashPoint = 0.5f;
	m_flashTime = 0.15f;
	m_curFlashTime = 0.0f;

	m_mesh.load("Bomb.fbx");
	m_mesh.setScale(m_scale);

	m_fuse.load("Bomb_fuse.fbx");
	m_fuse.setPosition(m_fuseOffset);
	m_fuse.setScale(m_scale);

	m_explosionSound.setSound("explosion");
	m_rubble.setSound("rubble");
	m_fuseStartSound.setSound("fuseStart");
	m_fuseSound.setSound("fuse");
	m_fuseEndSound.setSound("fuseEnd");
	m_bounceSound.setSound("bombBounce");

	m_color = float3(1);
	m_currentColor = m_color;
	m_flashColor = float3(1.0f, 0.25f, 0.25f);

	Taggable::attachTag(Tag::Tag_Pushable);
	Taggable::attachTag(Tag::Tag_TerrainCollision);
}

Dynamite::~Dynamite()
{
	if (m_explosionParticles.get())
		m_explosionParticles->markForDeletion();

	if (m_fuseParticles.get()) {
		m_fuseParticles->setEmitingState(false); // stop emitting
		m_fuseParticles->markForDeletion();
	}
}

void Dynamite::setMeshName(std::string name)
{
	m_mesh.load(name);
}

void Dynamite::setParticleName(std::string name)
{
	m_particleName = name;
}

void Dynamite::InitPhysics()
{
	float3 material(5, 5, 0.7f);
	physx::PxFilterData filterData(FilterGroups::ALL - FilterGroups::GROUP7, 0, 0, 0);
	physx::PxFilterData queryFilterData(FilterGroups::GROUP1 | FilterGroups::GROUP3, 0, 0, 0);
	attachSphere(float3(), DirectX::SimpleMath::Quaternion(), m_scale * m_meshRadius, material, false, true, false, filterData, queryFilterData);
	attachSphere(float3(), DirectX::SimpleMath::Quaternion(), m_scale * (m_meshRadius + 0.05f), material, false, false, true, filterData, queryFilterData);
	setMass(100);
}

void Dynamite::setExplosionParticles()
{
	if (m_explosionParticles == nullptr)
	{
		m_explosionParticles = SceneItem::getScene()->createGameObject<ParticleSystem>();
		m_explosionParticles->loadPreset(m_particleName);
	}
	m_explosionParticles->setPosition(getPosition());
	m_explosionParticles->burst();
}

void Dynamite::_draw(const float4x4& matrix)
{
	m_mesh.draw(matrix);

	m_fuse.draw(matrix);

	//{ // DEBUG draw expected path
	//	physx::PxVec3 ph_velocity = static_cast<physx::PxRigidDynamic*>(getActor())->getLinearVelocity();
	//	float3 velocity(ph_velocity.x, ph_velocity.y, ph_velocity.z);
	//	float mass = static_cast<physx::PxRigidDynamic*>(getActor())->getMass();
	//	float3 simPoses[60 * 3];
	//	float dt = 1.f / 60.f;
	//	float time = 0.f;
	//	for (size_t i = 0; i < 60 * 3; i++) {
	//		simPoses[i] = getPosition() + velocity * time + float3(0, -9.82f, 0) * (time * time) / 2.f;
	//		time += dt;
	//	}
	//	for (size_t i = 0; i < 60 * 3 - 1; i++)
	//		Graphics::getInstance()->debugDraw_line(simPoses[i], simPoses[i + 1], float3(1, 1, 1));
	//}
}

float Dynamite::getExplosionDamageByDistance(float damageRadius, float distanceToExplosion) const
{
	// Inverse calc of volume formula (V = (4/3) * pi * r^3)
	auto funcInverseVolume = [](float x) { return pow((x * 3.f) / (4.f * 3.1415f), 1.f / 3.f); };
	float normValue = funcInverseVolume(1);

	float radius_inner = damageRadius * (funcInverseVolume(1.f / 3.f) / normValue);
	float radius_middle = damageRadius * (funcInverseVolume(2.f / 3.f) / normValue);
	float radius_outer = damageRadius * (funcInverseVolume(3.f / 3.f) / normValue);
	float damage = 0;
	if (distanceToExplosion < radius_inner)
		damage = m_blastDamage * m_blastDamage_fatal;
	else if (distanceToExplosion < radius_middle)
		damage = m_blastDamage * m_blastDamage_heavy;
	else if (distanceToExplosion < radius_outer)
		damage = m_blastDamage * m_blastDamage_light;
	return damage;
}

void Dynamite::explode()
{
	m_ignited = false;
	m_detonationCountDown = 0.0;
	m_haveExploded = true;

	markForDeletion(); // delete object

	Scene* scene = SceneItem::getScene();

	float3 explosionPosition = getPosition();
	const float damageBlastRadius = m_blastRadius * 1.2f; // entities take damage from further away than explosion radius

	if (scene->m_mc->getAvgNormTerrainValueInArea(explosionPosition, m_blastRadius) >= m_terrainDamageSoundThreshold)
	{
		m_rubble.setPosition(explosionPosition);
		m_rubble.play();
	}


	// Destroy the terrain
	std::array<float, (UINT8)VoxelSubType::LENGTH> destruction = 
		scene->m_mc->damageSphere(explosionPosition, m_blastRadius, 0.5f);
	if (isHost()) {
		float3 voxelSize = scene->m_mc->getVoxelSize();
		float voxelVolume = voxelSize.x * voxelSize.y * voxelSize.z;
		float mineralVolumeDestruction = voxelVolume * destruction[(UINT8)VoxelSubType::Mineral] / 255.f;
		float mineralUnits = mineralVolumeDestruction * MINERALS_PER_VOLUME_UNIT;
		int mineralValue = (int)round(mineralUnits);
		if (mineralValue != 0) {
			// Spawn Shards
			int shardsToSpawn = mineralValue;
			for (size_t i = 0; i < shardsToSpawn; i++)
			{
				// spawn mineral shard
				Transformation shardTransform;
				float spawnRadius = m_blastRadius - 0.5f;
				shardTransform.setPosition(explosionPosition + Normalize(float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1))) * spawnRadius);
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

		// log destruction
		if (getOwner() == Network::getInstance()->getClientId()) {
			float totalDestruction = 0.f;
			for (size_t i = 0; i < (UINT8)VoxelSubType::LENGTH; i++)
				totalDestruction += voxelVolume * destruction[(UINT8)i] / 255.f;
			Network::getInstance()->getStatsManager().userStat_incrementTerrainDestroyedBomb(totalDestruction);
		}
	}

	//Scene::ExplodingLight expLight;
	//expLight.m_expLight.setDiffuseColor(getColor() * 2.0f);
	//expLight.m_expLight.setSpecularColor(float3(1.f, 1.f, 1.f));
	//expLight.m_expLight.setPosition(explosionPosition);
	//expLight.m_expLight.setRadius(5.f);
	//scene->m_explodingLights.push_back(expLight);

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Explode, NetworkMessageDestination::Clients);
		msg << explosionPosition;
		msg.send();
	}

	if (isHost())
	{
		// damage worms
		const std::vector<std::shared_ptr<Worm>>& worms = *scene->getGameObjects<Worm>();
		for (size_t i = 0; i < worms.size(); i++)
			worms[i]->damageSphere(explosionPosition, damageBlastRadius, (float)m_blastDamage, Network::getInstance()->getClientId());
	}

	// wake up mineral shards
	const std::vector<std::shared_ptr<MineralShard>>& shards = *scene->getGameObjects<MineralShard>();
	for (size_t i = 0; i < shards.size(); i++)
	{
		float3 toShard = shards[i]->getPosition() - explosionPosition;
		float distance = toShard.Length();
		toShard.Normalize();
		if (distance < m_blastRadius * 2.f) {
			shards[i]->wakeUp();
			//shards[i]->setVelocity(toShard * 1.f);
		}
	}

	// If player is within explosion radius
	float bombDistanceToPlayer = DirectX::SimpleMath::Vector3::Distance(scene->getPlayer().getCenterPosition(), explosionPosition);
	GP::getInstance()->startBombVibration(bombDistanceToPlayer);
	if (bombDistanceToPlayer <= damageBlastRadius)
	{
		// Player takes damage based on how close they where to the bomb
		float damage = getExplosionDamageByDistance(damageBlastRadius, bombDistanceToPlayer);
		float3 knockback = scene->getPlayer().getCenterPosition() - explosionPosition;
		knockback.Normalize();
		scene->getPlayer().dealDamage(damage, m_owner, NetShared::DamageType::Dynamite, knockback * m_knockbackStrength);
		Graphics::getInstance()->getCamera(0).shake(0.1f, 0.3f);
	}
	//Check if any minerals are within blast radius
	if (isHost())
	{
		Profiler::start("Check Minerals and bomb");
		float mineralExplosionErrorPadding = 0.02f + 0.1f; // reduces range of explosion to reduce issues regarding mineralshards spawning outside of terrain
		const std::vector<std::shared_ptr<Mineral>>* minerals = scene->getGameObjects<Mineral>();
		for (int m = 0; m < minerals->size(); m++)
		{
			float bombDistanceToMineral = DirectX::SimpleMath::Vector3::Distance(minerals->at(m)->getPosition(), explosionPosition);
			if (bombDistanceToMineral <= m_blastRadius - mineralExplosionErrorPadding)
			{
				//giveMineralToPlayer(3);
				const float damage = 50.f;

				if (getOwner() == Network::getInstance()->getClientId() && minerals->at(m)->getHealth() - damage < 0.f) {
					Network::getInstance()->getStatsManager().userStat_incrementDestroyedMineralsUsingBombs(1);
				}

				minerals->at(m)->takeDamage(damage, CLIENT_ID_NULL);
			}
		}
		Profiler::stop();

		Profiler::start("Check powerup boxes");
		const std::vector<std::shared_ptr<PowerupBox>>* powerupBoxes = scene->getGameObjects<PowerupBox>();
		for (int m = 0; m < powerupBoxes->size(); m++)
		{
			float bombDistanceToMineral = DirectX::SimpleMath::Vector3::Distance(powerupBoxes->at(m)->getPosition(), explosionPosition);
			if (bombDistanceToMineral <= m_blastRadius)
			{
				powerupBoxes->at(m)->takeDamage((float)m_blastDamage);
			}
		}
		Profiler::stop();
	}

	Profiler::start("Check decor objects");
	const std::vector<std::shared_ptr<DecorationObject>>* decor = scene->getGameObjects<DecorationObject>();
	for (int m = 0; m < decor->size(); m++)
	{
		float bombDistanceToMineral = DirectX::SimpleMath::Vector3::Distance(decor->at(m)->getPosition(), explosionPosition);
		if (bombDistanceToMineral <= m_blastRadius)
		{
			decor->at(m)->takeDamage(true);
		}
	}
	Profiler::stop();

	{ // Check for bot players
		const std::vector<std::shared_ptr<BotPlayer>>* botPlayers = getScene()->getGameObjects<BotPlayer>();
		for (size_t i = 0; i < botPlayers->size(); i++)
		{
			std::shared_ptr<BotPlayer> bot = botPlayers->at(i);
			// Player takes damage based on how close they where to the bomb
			float distToExplosion = (bot->getBodyPosition() - explosionPosition).Length();
			if (distToExplosion <= damageBlastRadius) {
				float damage = getExplosionDamageByDistance(damageBlastRadius, distToExplosion);
				float3 knockback = bot->getBodyPosition() - explosionPosition;
				knockback.Normalize();
				bot->dealDamage(damage, m_owner, NetShared::DamageType::Dynamite, knockback * m_knockbackStrength);
			}
		}
	}

	if (isHost()) {
		float3 explosionDir;
		const std::vector<std::shared_ptr<Dynamite>>* dynamites = scene->getGameObjects<Dynamite>();
		for (size_t iDyn = 0; iDyn < dynamites->size(); iDyn++)
		{
			Dynamite* dynamite = dynamites->at(iDyn).get();
			if (dynamite == this || dynamite->isMarkedForDeletion() || dynamite->getOwner() != m_owner)
				continue; // skip
			explosionDir = dynamite->getPosition() - getPosition();
			if (explosionDir.Length() <= m_blastRadius)
			{
				explosionDir.Normalize();
				dynamite->addForce(explosionDir * m_blastForce);
			}
		}
	}

	m_fuseSound.stop();
	m_explosionSound.setPosition(getPosition());
	m_explosionSound.play();

	setExplosionParticles();
}

DirectX::BoundingBox Dynamite::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void Dynamite::init(ClientID clientIdOwner, BombType type)
{
	m_owner = clientIdOwner;

	switch (type)
	{
	case BombType::Bomb:
		m_blastForce = 700.f;
		m_blastRadius = 1.1f;
		m_blastDamage = 90;
		break;
	case BombType::Cluster:
		m_blastForce = 70.f;
		m_blastRadius = 1.0f;
		m_blastDamage = 90;
		setMeshName("bomb_cluster.fbx");
		setParticleName("explosion_cluster");
		break;
	case BombType::ClusterChild:
		m_blastForce = 700.f * 0.5f;
		m_blastRadius = 1.1f;
		m_blastDamage = 90 / 2;
		setParticleName("explosion_clusterOffShoots");
		break;
	case BombType::BombUpgradeBase:
		m_blastForce = 700.f;
		m_blastRadius = 1.0f;
		m_blastDamage = 60;
		break;
	case BombType::BombUpgrade1:
		m_blastForce = 700.f;
		m_blastRadius = 1.2f;
		m_blastDamage = 80;
		break;
	case BombType::BombUpgrade2:
		m_blastForce = 700.f;
		m_blastRadius = 1.5f;
		m_blastDamage = 110;
		break;
	case BombType::BombUpgrade3:
		m_blastForce = 700.f;
		m_blastRadius = 2.0f;
		m_blastDamage = 150;
		break;
	}

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Init, NetworkMessageDestination::Clients);
		msg << clientIdOwner;
		msg << (int)type;
		msg.send();
	}
}

void Dynamite::ignite(float detonationTime)
{
	m_detonationTime = detonationTime;
	m_detonationCountDown = detonationTime;
	m_ignited = true;

	m_fuseStartSound.setPosition(getPosition());
	m_fuseStartSound.play();
	m_fuseSound.setPosition(getPosition());
	m_fuseSound.play();

	m_fuseParticles = getScene()->createGameObject<ParticleSystem>();
	m_fuseParticles->loadPreset("bombFuse");

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Ignite, NetworkMessageDestination::Clients);
		msg << detonationTime;
		msg.send();
	}
}

bool Dynamite::isIgnited() const
{
	return m_ignited;
}

void Dynamite::_update(float dt)
{
	if (m_bouncCurrentColdown > 0.0f)
	{
		m_bouncCurrentColdown -= dt;
	}

	if (isHost())
	{
		if (isPhysicsActive())
		{
			Transformation::setPosition(getActorPosition());
			Transformation::setRotation(getActorRotation());
		}

		{ // sync transform
			m_syncTimer += dt;
			if (m_syncTimer >= m_syncInterval) {
				m_syncTimer -= m_syncInterval;

				bool reliable = false;
				ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Transform, NetworkMessageDestination::Clients, reliable); // not reliable
				msg << getPosition();
				msg << getRotation();
				msg.send();
			}
		}
	}
	else
	{
		if (m_syncMessageReceived) {
			// interpolate position
			float3 desiredPosition = m_syncPosition;
			float3 currentPosition = getPosition();
			move((desiredPosition - currentPosition) * (1.f - (float)pow(0.000001f, dt)));

			// interpolate rotation
			setRotation(DirectX::SimpleMath::Quaternion::Lerp(getRotation(), m_syncRotation, 1.f - (float)pow(0.000001f, dt)));
		}

		// old interpolation
		//float travelSpeed = 30.0f;
		//float3 travelDir = m_targetPos - getPosition();
		//float dist = travelDir.Length();
		//travelDir.Normalize();
		//if (dist < 5)
		//	setPosition(getPosition() + travelDir * dist * travelSpeed * dt);
		//else
		//	setPosition(m_targetPos);
	}

	if (m_ignited)
	{
		m_detonationCountDown = max(m_detonationCountDown - dt, 0.f);

		if (m_flashingWarningColor)
		{
			m_curFlashTime += dt;

			if (m_curFlashTime >= m_flashTime)
			{
				m_currentColor = m_color;
				m_curFlashTime = 0.0f;
				m_flashingWarningColor = false;

				m_flashPoint /= 2.0f;
			}
		}
		else if (m_detonationTime != 0.0 && m_detonationCountDown / m_detonationTime <= m_flashPoint)
		{
			m_flashingWarningColor = true;
			m_currentColor = m_flashColor;

			if (m_held)
				GP::getInstance()->startBombFuseVibration();
		}
		m_mesh.setColor(m_currentColor);

		if (m_detonationCountDown <= 1.05 && !m_explosionLeadInStarted)
		{
			m_fuseEndSound.setPosition(getPosition());
			m_fuseEndSound.play();
			m_explosionLeadInStarted = true;
		}
		if (m_fuseEndSound.isPlaying())
		{
			m_fuseEndSound.setPosition(getPosition());
		}
		if (m_fuseStartSound.isPlaying())
		{
			m_fuseStartSound.setPosition(getPosition());
		}
		if (m_fuseSound.isPlaying())
		{
			m_fuseSound.setPosition(getPosition());
		}

		if (isHost() && m_detonationCountDown <= 0.0) // only host is allowed to explode by logic. Explode method will send message to clients to explode.
			explode();

		// fuse updating
		float lerpFactor = 1.f - (float)m_detonationCountDown / (float)m_detonationTime;
		m_fuse.setPosition(Lerp(m_fuseOffset, m_fuseOffset2, lerpFactor));
		m_fuse.setRotation(Lerp(DirectX::SimpleMath::Quaternion(), m_fuseRotOffset, lerpFactor));

		// fuse particles
		if (m_fuseParticles.get()) {
			float4x4 fuseTipMatrix = float4x4::CreateTranslation(m_fuseTipOffset) * m_fuse.getMatrix() * getMatrix();
			float3 fuseTipPosition = float3::Transform(float3::Zero, fuseTipMatrix);
			float3 fuseTipNormal = float3::TransformNormal(float3(1, 0, 0), fuseTipMatrix.Transpose().Invert());
			fuseTipNormal.Normalize();
			m_fuseParticles->setPosition(fuseTipPosition);
			m_fuseParticles->lookTo(fuseTipNormal);
		}
	}
}

void Dynamite::setColor(float3 c)
{
	m_color = c;
	m_currentColor = c;
}

float3 Dynamite::getColor() const
{
	return m_color;
}

ClientID Dynamite::getOwner() const
{
	return m_owner;
}

float Dynamite::getDetonationTime()
{
	return (float)m_detonationTime;
}

float Dynamite::getFuseTimer() const
{
	return (float)m_detonationCountDown;
}

bool Dynamite::haveExploded() const
{
	return m_haveExploded;
}

void Dynamite::onInternalMessage(int type, DataStream& message)
{
	InternalMessage msgType = static_cast<InternalMessage>(type);
	switch (msgType)
	{
	case InternalMessage::Init: {
		ClientID clientIdOwner;
		int type;
		message >> clientIdOwner >> type;
		init(clientIdOwner, (BombType)type);
		break;
	}
	case InternalMessage::Ignite: {
		float detonationTime;
		message >> detonationTime;
		ignite(detonationTime);
		break;
	}
	case InternalMessage::Transform: {
		message >> m_syncPosition >> m_syncRotation;
		m_syncMessageReceived = true;
		break;
	}
	case InternalMessage::IsHeld: {
		bool isHeld;
		message >> isHeld;
		setHeld(isHeld);
		break;
	}
	case InternalMessage::Explode: {
		float3 explosionPosition;
		message >> explosionPosition;
		setPosition(explosionPosition);
		explode();
		break;
	}
	}
}

void Dynamite::onCollision(GameObject* object)
{
	if (!m_held && m_bouncCurrentColdown <= 0.0f)
	{
		m_bouncCurrentColdown = m_bouncSoundColdown;
		m_bounceSound.setPosition(getPosition());
		m_bounceSound.play();
	}
}


