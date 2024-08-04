#include "pch.h"
#include <numeric>
#include "MagneticBomb.h"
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
#include "ExtendedSTL.h"

void MagneticBomb::setHeld(bool held)
{
	m_held = held;

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::IsHeld, ClientToServer::Clients);
		msg << held;
		msg.send();
	}
}

MagneticBomb::MagneticBomb() : GameObject(Identifier::GetClassID<MagneticBomb>(), PhysicsType::Dynamic)
{
	InitPhysics();

	m_explosionParticles = nullptr;

	m_ignited = false;
	m_haveExploded = false;
	m_held = false;
	m_flashPoint = 0.5f;

	m_mesh.load("Bomb.fbx");
	m_mesh.setScale(m_scale);

	m_fuse.load("Bomb_fuse.fbx");
	m_fuse.setPosition(m_fuseOffset);
	m_fuse.setScale(m_scale);

	m_explosionSound.setSound("explosion");
	m_fuseSound.setSound("fuse");

	m_color = float3(1);
	m_currentColor = m_color;
	m_flashColor = float3(1.0f, 0.25f, 0.25f);

	m_tickDamageTimer.setDuration(0.25);
	m_tickDamageTimer.setlooping(true);
	m_tickDamageTimer.setCallback([this]() {this->tickDamageMinerals(); });

	Taggable::attachTag(Tag::Tag_Pushable);
}

MagneticBomb::~MagneticBomb()
{
	if (m_explosionParticles.get())
		m_explosionParticles->markForDeletion();

	if (m_fuseParticles.get()) {
		m_fuseParticles->setEmitingState(false); // stop emitting
		m_fuseParticles->markForDeletion();
	}
}

void MagneticBomb::setMeshName(std::string name)
{
	m_mesh.load(name);
}

void MagneticBomb::setParticleName(std::string name)
{
	m_particleName = name;
}

void MagneticBomb::InitPhysics()
{
	float3 material(5, 5, 0.7f);
	physx::PxFilterData filterData(FilterGroups::ALL, 0, 0, 0);
	physx::PxFilterData queryFilterData(FilterGroups::GROUP1 | FilterGroups::GROUP3, 0, 0, 0);
	attachSphere(float3(), DirectX::SimpleMath::Quaternion(), m_scale * m_meshRadius, material, false, true, false, filterData, queryFilterData);
	setMass(100);
}

void MagneticBomb::setExplosionParticles()
{
	if (m_explosionParticles == nullptr)
	{
		m_explosionParticles = SceneItem::getScene()->createGameObject<ParticleSystem>();
		m_explosionParticles->loadPreset(m_particleName);
	}
	m_explosionParticles->setPosition(getPosition());
	m_explosionParticles->burst();
}

void MagneticBomb::_draw(const float4x4& matrix)
{
	m_mesh.draw(matrix);
	m_fuse.draw(matrix);

	if (m_ignited)	// improve state descriptions and replace? 
	{
		DebugDrawLineBatch batch;
		for (const auto weakMineral : m_targetMinerals)
		{
			if (auto mineral = weakMineral.lock())
				batch.add(getPosition(), mineral->getPosition(), float3(0.8, 0, 0.9));
		}
		batch.draw();
	}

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

float MagneticBomb::getExplosionDamageByDistance(float distanceToExplosion) const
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

void MagneticBomb::explode()
{
	m_ignited = false;
	m_detonationCountDown.stop();
	m_haveExploded = true;

	markForDeletion(); // delete object

	//Scene* scene = SceneItem::getScene();
	//float3 explosionPosition = getPosition();

	//// Destroy the terrain
	//std::array<float, (UINT8)VoxelSubType::LENGTH> destruction = { 0 };
	//scene->m_mc->damageSphere(explosionPosition, m_blastRadius, 0.5f, destruction);
	//if (isHost()) {
	//	float3 voxelSize = scene->m_mc->getVoxelSize();
	//	float voxelVolume = voxelSize.x * voxelSize.y * voxelSize.z;
	//	float mineralVolumeDestruction = voxelVolume * destruction[(UINT8)VoxelSubType::Mineral] / 255.f;
	//	float mineralUnits = mineralVolumeDestruction * MINERALS_PER_VOLUME_UNIT;
	//	int mineralValue = (int)round(mineralUnits);
	//	if (mineralValue != 0) {
	//		// Spawn Shards
	//		int shardsToSpawn = mineralValue;
	//		for (size_t i = 0; i < shardsToSpawn; i++)
	//		{
	//			// spawn mineral shard
	//			Transformation shardTransform;
	//			float spawnRadius = m_blastRadius - 0.5f;
	//			shardTransform.setPosition(explosionPosition + Normalize(float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1))) * spawnRadius);
	//			shardTransform.lookTo(float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1)));
	//			shardTransform.setScale(float3(1.f) * 1.5f);
	//			std::shared_ptr<GameObject> object = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_Shard, shardTransform.getPosition(), shardTransform.getRotation(), shardTransform.getScale());
	//			MineralShard* shardPtr = static_cast<MineralShard*>(object.get());
	//			float3 color = Mineral::s_mineralColors[rand() % Mineral::s_mineralColors.size()];
	//			std::string particleMeshName = Mineral::s_mineralParticles[rand() % Mineral::s_mineralParticles.size()];
	//			shardPtr->init(particleMeshName, color);
	//			float3 force = float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1));
	//			force.Normalize();
	//			force *= 2.f;
	//			shardPtr->addForce(force);
	//		}
	//	}
	//}

	////Scene::ExplodingLight expLight;
	////expLight.m_expLight.setDiffuseColor(getColor() * 2.0f);
	////expLight.m_expLight.setSpecularColor(float3(1.f, 1.f, 1.f));
	////expLight.m_expLight.setPosition(explosionPosition);
	////expLight.m_expLight.setRadius(5.f);
	////scene->m_explodingLights.push_back(expLight);

	//if (isHost()) {
	//	ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Explode, ClientToServer::Clients);
	//	msg << explosionPosition;
	//	msg.send();
	//}

	//if (isHost())
	//{
	//	// damage worms
	//	for (auto& worm : *scene->getGameObjects<Worm>())
	//		worm->damageSphere(explosionPosition, m_blastRadius, (float)m_blastDamage, Client::getInstance()->getClientId());
	//}

	//auto inRange = [explosionPosition](auto& gameObject, float radius)
	//	{ return float3::Distance(gameObject->getPosition(), explosionPosition) <= radius; };

	//// wake up mineral shards	
	//for (auto& shard : *scene->getGameObjects<MineralShard>())
	//{
	//	if (inRange(shard, m_blastRadius * 2.f))
	//		shard->wakeUp();
	//}

	//// If player is within explosion radius
	//float bombDistanceToPlayer = float3::Distance(scene->getPlayer().getCenterPosition(), explosionPosition);
	//GP::getInstance()->startBombVibration(bombDistanceToPlayer);
	//if (bombDistanceToPlayer <= m_blastRadius)
	//{
	//	// Player takes damage based on how close they where to the bomb
	//	float damage = getExplosionDamageByDistance(bombDistanceToPlayer);
	//	float3 knockback = scene->getPlayer().getCenterPosition() - explosionPosition;
	//	knockback.Normalize();
	//	scene->getPlayer().dealDamage(damage, m_owner, NetShared::DamageType::Dynamite, knockback * m_knockbackStrength);
	//	Graphics::getInstance()->getCamera(0).shake(0.1f, 0.3f);
	//}
	////Check if any minerals are within blast radius
	//if (isHost())
	//{
	//	Profiler::start("Check Minerals and bomb");
	//	float mineralExplosionErrorPadding = 0.02f + 0.1f; // reduces range of explosion to reduce issues regarding mineralshards spawning outside of terrain


	//	for (auto& mineral : *scene->getGameObjects<Mineral>())
	//	{
	//		if (inRange(mineral, m_blastRadius - mineralExplosionErrorPadding))
	//		{
	//			//giveMineralToPlayer(3);
	//			mineral->takeDamageAndSpawnShards(50);
	//		}
	//	}
	//	Profiler::stop();

	//	Profiler::start("Check powerup boxes");

	//	for (auto& powerupBox : *scene->getGameObjects<PowerupBox>())
	//	{
	//		if (inRange(powerupBox, m_blastRadius))
	//		{
	//			//powerupBoxes->at(m)->takeDamage(m_blastDamage);

	//			NetworkPowerupBox box;
	//			box.networkId = powerupBox->getNetworkId();
	//			box.dmg = 50; // hardcoded damage
	//			box.position = powerupBox->getCenterPosition();
	//			box.type = powerupBox->getPowerupType();

	//			Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::DamagePowerupBox, box);
	//		}
	//	}
	//	Profiler::stop();
	//}

	//Profiler::start("Check decor objects");
	//for (auto& decor : *scene->getGameObjects<DecorationObject>())
	//{
	//	if (inRange(decor, m_blastRadius))
	//	{
	//		decor->takeDamage(true);
	//	}
	//}
	//Profiler::stop();

	//{ // Check for bot players
	//	for (auto& bot : *scene->getGameObjects<BotPlayer>())
	//	{
	//		// Player takes damage based on how close they where to the bomb
	//		float distToExplosion = (bot->getBodyPosition() - explosionPosition).Length();
	//		if (distToExplosion <= m_blastRadius)
	//		{
	//			float damage = getExplosionDamageByDistance(distToExplosion);
	//			float3 knockback = bot->getBodyPosition() - explosionPosition;
	//			knockback.Normalize();
	//			bot->dealDamage(damage, m_owner, NetShared::DamageType::Dynamite, knockback * m_knockbackStrength);
	//		}
	//	}
	//}

	//if (isHost()) {
	//	auto tryAddKnockback = [&](auto& bomb)
	//		{
	//			if (bomb->getID() == this->getID() || bomb->isMarkedForDeletion() || bomb->getOwner() != m_owner)
	//				return; // skip
	//			float3 explosionDir = bomb->getPosition() - explosionPosition;
	//			if (explosionDir.Length() <= m_blastRadius)
	//			{
	//				explosionDir.Normalize();
	//				bomb->addForce(explosionDir * m_blastForce);
	//			}
	//		};
	//	std::ranges::for_each(*scene->getGameObjects<Dynamite>(), tryAddKnockback);
	//	std::ranges::for_each(*scene->getGameObjects<MagneticBomb>(), tryAddKnockback);
	//}
	//m_fuseSound.stop();
	//m_explosionSound.setPosition(getPosition());
	//m_explosionSound.play();

	//setExplosionParticles();
}

DirectX::BoundingBox MagneticBomb::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void MagneticBomb::init(ClientID clientIdOwner)
{
	m_owner = clientIdOwner;

	m_blastForce = 700.f;
	m_blastRadius = 1.f;
	m_blastDamage = 90;


	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Init, ClientToServer::Clients);
		msg << clientIdOwner;
		msg.send();
	}
}

void MagneticBomb::ignite()
{
	m_detonationCountDown.start();
	m_tickDamageTimer.start();
	m_ignited = true;

	m_fuseSound.setPosition(getPosition());
	m_fuseSound.play();

	m_fuseParticles = getScene()->createGameObject<ParticleSystem>();
	m_fuseParticles->loadPreset("bombFuse");

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Ignite, ClientToServer::Clients);
		msg << m_detonationCountDown.getDuration();
		msg.send();
	}
}

void MagneticBomb::ignite(float detonationTime)
{
	m_detonationCountDown.setDuration(detonationTime);
	ignite();
}

void MagneticBomb::update(double dt)
{
	NetworkObjectIdentifier::collectMessages();
	if (isHost())
	{
		if (isPhysicsActive())
		{
			Transformation::setPosition(getActorPosition());
			Transformation::setRotation(getActorRotation());
		}

		{ // sync transform
			if (m_syncTimer.update()) {
				const bool reliable = false;
				ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Transform, ClientToServer::Clients, reliable); // not reliable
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
		//	setPosition(getPosition() + travelDir * dist * travelSpeed * (float)dt);
		//else
		//	setPosition(m_targetPos);
	}

	if (m_ignited)
	{
		m_detonationCountDown.update();
		if (isHost())
		{
			m_tickDamageTimer.update();
		}

		updateFlash();
		seekMinerals();	 // for visual effect and movement
		if (isHost())
			updateMovement(dt); // after seekMinerals

		if (isHost() && m_detonationCountDown.getTriggered()) // only host is allowed to explode by logic. Explode method will send message to clients to explode.
			explode();

		// fuse updating
		float lerpFactor = m_detonationCountDown.getTimeFrac();
		m_fuse.setPosition(Lerp(m_fuseOffset, m_fuseOffset2, lerpFactor));
		m_fuse.setRotation(Lerp(DirectX::SimpleMath::Quaternion(), m_fuseRotOffset, lerpFactor));
		m_fuseSound.setPosition(getPosition());

		// fuse particles
		if (m_fuseParticles.get()) {
			float4x4 fuseTipMatrix = float4x4::CreateTranslation(m_fuseTipOffset) * m_fuse.getMatrix() * getMatrix();
			float3 fuseTipPosition = float3::Transform(float3::Zero, fuseTipMatrix);
			float3 fuseTipNormal = float3::TransformNormal(float3(1, 0, 0), fuseTipMatrix.Transpose().Invert());
			fuseTipNormal.Normalize();
			m_fuseParticles->setPosition(fuseTipPosition);
			m_fuseParticles->lookTo(fuseTipNormal);
		}

		if (isHost())
		{
			auto inRange = [position = getPosition(), radius = m_blastRadius](const auto& obj)
				{ return float3::Distance(obj->getPosition(), position) < radius; };

			for (auto mineral : *getScene()->getGameObjects<MineralShard>())
			{
				if (inRange(mineral))
				{
					mineral->wakeUp();
					float3 dir = getPosition() - mineral->getPosition();
					dir.Normalize();
					const float attractSpeed = 0.04f;
					mineral->move(dir * attractSpeed);			// bug: pulls through terrain
					//mineral->setPosition(getPosition());
				}
			}
		}
	}
}

void MagneticBomb::setColor(float3 c)
{
	m_color = c;
	m_currentColor = c;
}

float3 MagneticBomb::getColor() const
{
	return m_color;
}

ClientID MagneticBomb::getOwner() const
{
	return m_owner;
}

float MagneticBomb::getDetonationTime() const
{
	return (float)m_detonationCountDown.getDuration();
}

float MagneticBomb::getFuseTimer() const
{
	return (float)m_detonationCountDown.getTimePassed();
}

bool MagneticBomb::haveExploded() const
{
	return m_haveExploded;
}

void MagneticBomb::onInternalMessage(int type, DataStream& message)
{
	InternalMessage msgType = static_cast<InternalMessage>(type);
	switch (msgType)
	{
	case InternalMessage::Init: {
		ClientID clientIdOwner;
		int type;
		message >> clientIdOwner >> type;
		init(clientIdOwner);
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

// comment: So no one else spends way too much time debugging this again. Standard player is red, so flash does work even though it looks like it doesn't.
void MagneticBomb::updateFlash()
{
	if (m_flashTimer.getActive())
	{
		if (m_flashTimer.update())
		{
			m_currentColor = m_color;
			m_flashPoint /= 2.0f;
		}
	}
	else if (1.f - m_detonationCountDown.getTimeFrac() <= m_flashPoint)
	{
		m_currentColor = m_flashColor;
		m_flashTimer.start();
		if (m_held)
			GP::getInstance()->startBombFuseVibration();
	}
	m_mesh.setColor(m_currentColor);
}

void MagneticBomb::seekMinerals()
{
	std::erase_if(m_targetMinerals, [](std::weak_ptr<Mineral>& ptr) {return ptr.expired(); });

	for (const auto& mineral : *getScene()->getGameObjects<Mineral>())
	{
		const bool isInRange = float3::Distance(getPosition(), mineral->getPosition()) < m_blastRadius;
		if (isInRange)
			xtd::uniquePushBack(m_targetMinerals, mineral, &std::weak_ptr<Mineral>::lock);	// compare weak_ptr.lock() == shared_ptr
	}

}

void MagneticBomb::updateMovement(float dt)
{
	// temp
	if (!m_targetMinerals.empty())
		m_hasSlowed = true;

	if (!m_hasSlowed)
		return;

	const int nrTargets = max(m_targetMinerals.size(), 1);
	physx::PxRigidDynamic* actor = static_cast<physx::PxRigidDynamic*>(getActor());

	actor->setActorFlag(physx::PxActorFlag::eDISABLE_GRAVITY, 0 < nrTargets);

	// drag / slowdown
	const physx::PxVec3 vel = actor->getLinearVelocity();
	const float dragCoefficient = 5;
	const float dragFactor = (1.f - (1.f / pow(2, nrTargets))) * dt * dragCoefficient;
	const physx::PxVec3 drag = -vel * dragFactor;
	actor->addForce(drag, physx::PxForceMode::Enum::eVELOCITY_CHANGE);

	// appoach mean. had in mind a semi-boids kinda thing.
	if (nrTargets > 1)
	{
		const float3 sumPos = std::accumulate(m_targetMinerals.begin(), m_targetMinerals.end(), float3{ 0.f },
			[](float3 sum, const auto& element) {return element.lock()->getPosition() + sum; });
		const float3 meanPos = sumPos / nrTargets;
		const float3 toMean = meanPos - getPosition();
		addForce(toMean * 1, physx::PxForceMode::Enum::eACCELERATION);
	}

	// Alt: I also had in mind something similar to the pokéball throw. 
	// as in 
	// 1. normal throw, 
	// 2. bounce away while slowing in air
	// 3. then send laser-ish that sucks up minerals around
}

void MagneticBomb::tickDamageMinerals()
{
	Scene* scene = SceneItem::getScene();
	auto inRange = [position = getPosition(), radius = m_blastRadius](const auto& obj)
		{ return float3::Distance(obj->getPosition(), position) < radius; };
	for (auto weakMineral : m_targetMinerals)
	{
		if (std::shared_ptr<Mineral> sharedMineral = weakMineral.lock())
			if (inRange(sharedMineral))
			{
				const float dps = 20;
				sharedMineral->takeDamageAndSpawnShards(dps * m_tickDamageTimer.getDuration());
			}
	}
}

