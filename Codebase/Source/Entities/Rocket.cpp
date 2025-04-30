#include "pch.h"
#include "Rocket.h"
#include "Scene.h"
#include "Worm.h"
#include "GamePadHandler.h"
#include "Profiler.h"
#include "DecorationObject.h"

void Rocket::onInternalMessage(int type, DataStream& message)
{
	InternalMessage msgType = static_cast<InternalMessage>(type);
	switch (msgType)
	{
	case InternalMessage::Init: {
		// read message payload
		ClientID clientIdOwner;
		float flyPathArcOffset;
		message >> clientIdOwner;
		message >> flyPathArcOffset;
		// init object
		init(clientIdOwner);
		initParams(flyPathArcOffset);
		break;
	}
	case InternalMessage::Transform: {
		message >> m_pathPosition >> m_startDir;
		break;
	}
	case InternalMessage::Explode: {
		float3 explosionPosition;
		message >> explosionPosition;
		setPosition(explosionPosition);
		explode();
		break;
	}
	case InternalMessage::Reflect: {
		float3 sourcePosition;
		ClientID ownerId;
		message >> sourcePosition >> ownerId;
		onReflect(sourcePosition, ownerId);
		break;
	}
	case InternalMessage::ChangeOwner: {
		ClientID clientId;
		message >> clientId;
		m_owner = clientId;
		break;
	}
	}
}

void Rocket::_draw(const float4x4& matrix)
{
	m_mesh.draw(matrix);
}

void Rocket::_update(double dt)
{
	if (!SceneItem::isLinked())
		return;
	Scene& scene = *getScene();

	NetworkObjectIdentifier::collectMessages();
	if (isHost())
	{
		// Explosion Trigger
		if (m_explodeEventReceived) {
			m_explodeEventReceived = false;
			explode();
		}
	}
	else {

	}

	// Movement
	if (m_isInitialized)
		updateMovement(dt);

	// Trail Particles
	if (m_trailParticles.get()) {
		m_trailParticles->setPosition(getPosition());
	}

	// Light
	m_light.setPosition(getPosition());
	m_light.draw();

	// Sound
	m_flyingSound.setPosition(getPosition());
}

void Rocket::InitPhysics()
{
	float3 material(5, 5, 0.7f);
	physx::PxFilterData filterData(FilterGroups::ALL, 0, 0, 0);
	physx::PxFilterData queryFilterData(FilterGroups::GROUP1 | FilterGroups::GROUP3, 0, 0, 0);
	attachCapsule(
		float3(),															// pos
		Quaternion::CreateFromAxisAngle(float3(0, 1, 0), DirectX::XM_PIDIV2),// rot
		m_rocketRadius,														// capsule radius 
		m_rocketLength / 2.f,												// capsule height
		material,															// material
		filterData,															// filter data
		queryFilterData,													// query filter data
		true);																// is trigger shape
	setMass(m_mass);
}

void Rocket::initParams(float flyPathArcOffset)
{
	m_startPos = getPosition();
	m_pathPosition = getPosition();
	m_startDir = getForward();
	m_flyPathArcOffset = flyPathArcOffset;
	m_flyPathAcc = 0.f;

	m_light.setIntensity(m_lightIntensity);
	m_light.setColor(m_lightColor);

	m_blastForce = 600.f;
	m_blastRadius = 0.85f;
	m_blastDamage = 60;

	if (m_trailParticles.get() == nullptr)
	{
		m_trailParticles = SceneItem::getScene()->createGameObject<ParticleSystem>();
		m_trailParticles->loadPreset(m_particleTrailName);
	}
}

void Rocket::updateMovement(double dt)
{
	if (isHost()) {
		// homing towards enemies
		const std::vector<std::shared_ptr<BotPlayer>>& bots = *getScene()->getGameObjects<BotPlayer>();
		const std::vector<std::shared_ptr<EnemyPlayer>>& enemies = *getScene()->getGameObjects<EnemyPlayer>();
		std::vector<GameObject*> candidates;
		for (size_t i = 0; i < bots.size(); i++)
			candidates.push_back(bots[i].get());
		for (size_t i = 0; i < enemies.size(); i++)
			candidates.push_back(enemies[i].get());
		// find optimal target
		float targetScore = 0.f;
		GameObject* target = nullptr;
		for (size_t i = 0; i < candidates.size(); i++)
		{
			GameObject* enemy = candidates[i];
			float3 srcPos = getPosition();
			float3 srcDir = m_startDir;
			const float3 feetToBodyOffset(0, 0.22f, 0);
			float3 trgPos = enemy->getPosition() + feetToBodyOffset;

			float3 toTarget = trgPos - srcPos;
			float targetDist = toTarget.Length();
			toTarget /= targetDist;
			float targetAngle = acos(srcDir.Dot(toTarget));
			if (targetDist < m_homingParam_locking_maxDist && targetAngle < m_homingParam_locking_maxAngle) {
				float score = targetDist * m_homingParam_targeting_distFactor + (targetAngle / m_homingParam_locking_maxAngle) * m_homingParam_targeting_angleFactor;
				if (target == nullptr || score < targetScore) {
					float3 interPos, interDir;
					if (!getScene()->m_mc->raycast(srcPos, toTarget, targetDist, interPos, interDir)) { // if free path to target
						targetScore = score;
						target = enemy;
					}
				}
			}
		}
		if (target) {
			float3 toTarget = Normalize(target->getPosition() - getPosition());
			// angle towards target
			float3 perpDir = Normalize(m_startDir.Cross(toTarget));
			m_startDir = float3::TransformNormal(m_startDir, float4x4::CreateFromAxisAngle(perpDir, m_homingParam_steeringAngle * (float)dt));
		}
	}

	float3 previousPosition = getPosition();
	// Movement
	m_flyPathAcc += (float)dt;
	float4x4 pathMat = float4x4::CreateWorld(float3::Zero, -m_startDir, float3::Up); // Note: Strange behaviour. Func inverts forward param.
	float3 localPath = calcLocalPath(m_flyPathAcc);
	float3 worldWigglePos = float3::Transform(localPath, pathMat);
	m_pathPosition += m_startDir * m_velocitySpeed * (float)dt;
	setPosition(m_pathPosition + worldWigglePos);
	// Rotation
	float3 rotForward = (dt == 0.0 ?
		m_startDir :
		Normalize(getPosition() - previousPosition));
	lookTo(rotForward);

	// sync
	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Transform, NetworkMessageDestination::Clients, false);
		msg << m_pathPosition << m_startDir;
		msg.send();
	}
}

float Rocket::getExplosionDamageByDistance(float distanceToExplosion) const
{
	float radius_inner = m_blastRadius * 0.5f;
	float radius_middle = m_blastRadius * 0.75f;
	float radius_outer = m_blastRadius * 1.f;
	float damage = 0;
	if (distanceToExplosion < radius_inner)
		damage = m_blastDamage * m_blastDamage_fatal;
	else if (distanceToExplosion < radius_middle)
		damage = m_blastDamage * m_blastDamage_heavy;
	else if (distanceToExplosion < radius_outer)
		damage = m_blastDamage * m_blastDamage_light;
	return damage;
}

void Rocket::createExplosionParticles()
{
	if (m_explosionParticles.get() == nullptr)
	{
		m_explosionParticles = SceneItem::getScene()->createGameObject<ParticleSystem>();
		m_explosionParticles->loadPreset(m_particleName);
	}
	m_explosionParticles->setPosition(getPosition());
	m_explosionParticles->burst();
}

void Rocket::explode()
{
	markForDeletion(); // delete object

	if (!SceneItem::isLinked())
		return;
	Scene* scene = SceneItem::getScene();

	float3 explosionPosition = getPosition();

	// Destroy the terrain
	std::array<float, (UINT8)VoxelSubType::LENGTH> destruction = { 0 };
	scene->m_mc->damageSphere(explosionPosition, m_blastRadius, 0.5f, destruction);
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
	}

	// sync event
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
			worms[i]->damageSphere(explosionPosition, m_blastRadius, (float)m_blastDamage, Network::getInstance()->getClientId());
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
	if (bombDistanceToPlayer <= m_blastRadius)
	{
		// Player takes damage based on how close they where to the bomb
		float damage = getExplosionDamageByDistance(bombDistanceToPlayer);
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
				minerals->at(m)->takeDamage(50, CLIENT_ID_NULL); // kill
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
			if (distToExplosion <= m_blastRadius) {
				float damage = getExplosionDamageByDistance(distToExplosion);
				float3 knockback = bot->getBodyPosition() - explosionPosition;
				knockback.Normalize();
				bot->dealDamage(damage, m_owner, NetShared::DamageType::Dynamite, knockback * m_knockbackStrength);
			}
		}
	}

	m_flyingSound.stop();
	m_explosionSound.setPosition(getPosition());
	m_explosionSound.play();

	createExplosionParticles();
}

void Rocket::onCollision(GameObject* object)
{
	m_explodeEventReceived = true;
}

float3 Rocket::calcLocalPath(float t) const
{
	float3 localPos = float3(
		m_flyArcRadius * cos(m_flyArcSporadity * (t + m_flyPathArcOffset) * 7), // X
		m_flyArcRadius * sin(m_flyArcSporadity * (t + m_flyPathArcOffset) * 5), // Y
		0
	);
	// Fade sporadity
	float sporadityFadeIn = 1.f - pow(1.f / (t + 1), m_flyArcSporadityFadeInPower);
	localPos *= sporadityFadeIn;
	return localPos;
}

void Rocket::onReflect(float3 sourcePosition, ClientID ownerId)
{
	if (isHost()) {
		// Reflect the rocket
		float3 toSource = sourcePosition - getPosition();
		toSource.Normalize();
		lookTo(-toSource);
		initParams(m_flyPathArcOffset); // reset path
		// Change owner
		m_owner = ownerId;
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::ChangeOwner, NetworkMessageDestination::Clients);
		msg << m_owner;
		msg.send();
	}
	else {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Reflect, NetworkMessageDestination::Host);
		msg << sourcePosition << ownerId;
		msg.send();
	}
}

DirectX::BoundingBox Rocket::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void Rocket::init(ClientID clientIdOwner)
{
	m_isInitialized = true;
	m_owner = clientIdOwner;

	if (isHost()) {
		// Note: client shall call initParams during internal init message.
		float flyPathArcOffset = RandomFloat(0, 10);
		initParams(flyPathArcOffset);
		// Dispatch internal message
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Init, NetworkMessageDestination::Clients);
		msg << clientIdOwner;
		msg << m_flyPathArcOffset;
		msg.send();
	}

	m_flyingSound.play();
}

Rocket::Rocket() : GameObject(Identifier::GetClassID<Rocket>(), PhysicsType::Kinematic)
{
	ECS_Entity::addComponent<TagInterface_Reflectable>(static_cast<TagInterface_Reflectable*>(this));

	InitPhysics();

	m_mesh.load(m_meshName);
	//m_mesh.setScale(float3(m_rocketRadius, m_rocketRadius, m_rocketLength)); // for cube
	m_mesh.setScale(0.035f);
	m_mesh.rotateByAxis(float3::Right, DirectX::XM_PI / 2.f);

	m_explosionSound.setSound("rocketExplosion");
	m_flyingSound.setSound("flyingRocket");

	Taggable::attachTag(Tag::Tag_TerrainCollision);
}

Rocket::~Rocket()
{
	if (m_explosionParticles.get())
		m_explosionParticles->markForDeletion();
	if (m_trailParticles.get()) {
		m_trailParticles->setEmitingState(false); // will be removed when no particle remains.
		m_trailParticles->markForDeletion();
	}
}
