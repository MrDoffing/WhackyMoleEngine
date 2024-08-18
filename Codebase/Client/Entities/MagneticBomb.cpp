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
	if (m_state == State::Held && held == false)
	{
		// transition to projectile
		m_state = State::Projectile;
	}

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

	if (m_state == State::Exploded)	// improve state descriptions and replace? 
	{
		DebugDrawLineBatch batch;
		// todo: draw sphere or something to visualize range
		// 
		// general lines to see range
		//for (int i = 0; i < 10; i++)
		//{
		//	float x = fmod(i, 2) - 1.f;
		//	float y = fmod(x * 30, 2) - 1.f;
		//	float z = fmod(x * 124, 2) - 1.f;
		//	float3 dir = float3{ x, y, z };
		//	dir.Normalize();

		//	batch.add(getPosition(), getPosition() + dir * m_blastRadius, float3(0.2, 0.2, 0.9));
		//}

		if (m_damageVisualCueTimer.getActive())
		{
			for (const auto weakMineral : m_targetMinerals)
			{
				if (auto mineral = weakMineral.lock())
					batch.add(getPosition(), mineral->getPosition(), float3(0.8, 0, 0.9));
			}
			batch.draw();
		}
	}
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
	m_state = State::Exploded;
	m_detonationCountDown.stop();
	m_tickDamageTimer.start();
	m_explodingDurationTimer.start();

	setColor(float3(0.7f, 0.7f, 1.f));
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

	m_fuseSound.setPosition(getPosition());
	m_fuseSound.play();

	m_fuseParticles = getScene()->createGameObject<ParticleSystem>();
	m_fuseParticles->loadPreset("bombFuse");

	if (isHost())
	{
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

		// sync transform
		if (m_syncTimer.update())
		{
			constexpr bool reliable = false;
			ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Transform, ClientToServer::Clients, reliable); // not reliable
			msg << getPosition();
			msg << getRotation();
			msg.send();
		}
	}
	else
	{
		if (m_syncMessageReceived) {
			// interpolate position
			const float3 desiredPosition = m_syncPosition;
			const float3 currentPosition = getPosition();
			move((desiredPosition - currentPosition) * (1.f - (float)pow(0.000001f, dt)));

			// interpolate rotation
			setRotation(DirectX::SimpleMath::Quaternion::Lerp(getRotation(), m_syncRotation, 1.f - (float)pow(0.000001f, dt)));
		}
	}

	switch (m_state)
	{
	case State::Held:
	{
		updateHeld(dt);
		break;
	}
	case State::Projectile:
	{
		updateProjectile(dt);
		break;
	}
	case State::Exploded:
	{
		updateExploded(dt);
		break;
	}
	default:
		ErrorLogger::logError("Undefined Magnetic bomb state");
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
		if (m_state == State::Held)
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
	const int nrTargets = max(m_targetMinerals.size(), 1);
	physx::PxRigidDynamic* actor = static_cast<physx::PxRigidDynamic*>(getActor());

	actor->setActorFlag(physx::PxActorFlag::eDISABLE_GRAVITY, true);

	// drag / slowdown
	const physx::PxVec3 vel = actor->getLinearVelocity();
	const float dragCoefficient = 10;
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

void MagneticBomb::applyTickDamage()
{
	Scene* scene = SceneItem::getScene();
	auto inRange = [position = getPosition(), radius = m_blastRadius](const float3& obj)
		{ return float3::Distance(obj, position) < radius; };

	// If player is within explosion radius
	float bombDistanceToPlayer = DirectX::SimpleMath::Vector3::Distance(scene->getPlayer().getCenterPosition(), getPosition());
	GP::getInstance()->startBombVibration(bombDistanceToPlayer);		// may want to adjust
	if (bombDistanceToPlayer <= m_blastRadius)
	{
		PlayerClient& player = scene->getPlayer();		

		float3 knockback = player.getCenterPosition() - getPosition();
		knockback.Normalize();

		player.dealDamage(getTickDamage(), m_owner, NetShared::DamageType::Dynamite, knockback * m_knockbackStrength);
		Graphics::getInstance()->getCamera(0).shake(0.01f, 0.1f);
	}

	for (auto& weakPtrMineral : m_targetMinerals)			// do i want targeted left? Yes, for the drawing 
	{
		if (std::shared_ptr<Mineral> sharedMineral = weakPtrMineral.lock())
		{
			if (inRange(sharedMineral->getPosition()))
			{
				sharedMineral->takeDamageAndSpawnShards(getTickDamage());
			}
		}
	}

	for (auto& bot : *scene->getGameObjects<BotPlayer>())
	{
		if (inRange(bot->getBodyPosition()))
		{
			float3 knockback = bot->getBodyPosition() - getPosition();
			knockback.Normalize();
			bot->dealDamage(getTickDamage(), m_owner, NetShared::DamageType::Dynamite, knockback * m_knockbackStrength);
		}
	}

	if (isHost())
	{
		// damage Larry
		for (auto& worm : *scene->getGameObjects<Worm>())
			worm->damageSphere(getPosition(), m_blastRadius, getTickDamage(), Client::getInstance()->getClientId());
	}

	// todo: store positions of damaged entities in array for drawing
	m_damageVisualCueTimer.start();
}

float MagneticBomb::getTickDamage() const
{
	return m_blastDamage * m_tickDamageTimer.getDuration();
}

void MagneticBomb::updateHeld(float dt)
{
	m_detonationCountDown.update();
	updateFlash();
	updateFuse();

	if (m_detonationCountDown.getTriggered())
	{
		m_state = State::Exploded;
	}
	if (isHost() && m_detonationCountDown.getTriggered()) // only host is allowed to explode by logic. Explode method will send message to clients to explode.
		explode();

}

void MagneticBomb::updateProjectile(float dt)
{
	m_detonationCountDown.update();
	updateFlash();
	updateFuse();

	// seek minerals or bounce

	if (m_detonationCountDown.getTriggered())
	{
		m_state = State::Exploded;
	}
	if (isHost() && m_detonationCountDown.getTriggered()) // only host is allowed to explode by logic. Explode method will send message to clients to explode.
		explode();

	// plan: check for bounce? visual cues etc.
	// maybe not stay identical 
}

void MagneticBomb::updateExploded(float dt)
{
	seekMinerals();	 // for visual effect and movement

	if (isHost())
	{
		if (m_tickDamageTimer.update())
			applyTickDamage();

		updateMovement(dt); // after seekMinerals

		// gather shards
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
				mineral->move(dir * attractSpeed);			// bug: pulls through terrain. idea: check wall between first? Think audio does that
			}
		}
	}

	if (m_explodingDurationTimer.update())
		markForDeletion();
}

void MagneticBomb::updateFuse()
{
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
}

