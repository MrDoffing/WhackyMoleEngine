#include "pch.h"
#include "DetonableSticky.h"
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

void DetonableSticky::setHeld(bool held)
{
	m_held = held;

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::IsHeld, ClientToServer::Clients);
		msg << held;
		msg.send();
	}
}

DetonableSticky::DetonableSticky() : GameObject(Identifier::GetClassID<DetonableSticky>(), PhysicsType::Dynamic)
{
	InitPhysics();

	m_mesh.load("Bomb.fbx");
	m_mesh.setScale(m_scale);

	m_fuse.load("Bomb_fuse.fbx");
	m_fuse.setPosition(m_fuseOffset);
	m_fuse.setScale(m_scale);

	m_explosionSound.setSound("small_explosion");
	m_explosionSound.setOcclusionMuffle(0.5f, 0.5f);
	m_fuseSound.setSound("fuse");
	m_fuseSound.setVolume(0.25f);
	m_explosionSound.setSoundAttenuation(negativeExponentialAttenuation, 0.0f, 0.0f, true, 1.0f, 0.0f, 1.0f, 15.0f);
	m_fuseSound.setSoundAttenuation(exponentialAttenuation, 0.57f, 1.0f, true, 1.0f, 0.0f, 0.0f, 15.0f);

	m_color = float3(1);

	Taggable::attachTag(Tag::Tag_Pushable);
}

DetonableSticky::~DetonableSticky()
{
	if (m_explosionParticles.get())
		m_explosionParticles->markForDeletion();

	if (m_fuseParticles.get()) {
		m_fuseParticles->setEmitingState(false); // stop emitting
		m_fuseParticles->markForDeletion();
	}
}

void DetonableSticky::setMeshName(std::string name)
{
	m_mesh.load(name);
}

void DetonableSticky::setParticleName(std::string name)
{
	m_particleName = name;
}

void DetonableSticky::InitPhysics()
{
	float3 material(5, 5, 0.7f);
	physx::PxFilterData filterData(FilterGroups::ALL, 0, 0, 0);
	physx::PxFilterData queryFilterData(FilterGroups::GROUP1 | FilterGroups::GROUP3, 0, 0, 0);
	bool isTriggerShape = true;
	attachSphere(float3(), DirectX::SimpleMath::Quaternion(), m_scale * m_meshRadius, material, false, false, isTriggerShape, filterData, queryFilterData);
	setMass(100);
}

void DetonableSticky::setExplosionParticles()
{
	if (m_explosionParticles == nullptr)
	{
		m_explosionParticles = SceneItem::getScene()->createGameObject<ParticleSystem>();
		m_explosionParticles->loadPreset(m_particleName);
	}
	m_explosionParticles->setPosition(getPosition());
	m_explosionParticles->burst();
}

void DetonableSticky::_draw(const float4x4& matrix)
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

float DetonableSticky::getExplosionDamageByDistance(float distanceToExplosion) const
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

void DetonableSticky::explode()
{
	m_ignited = false;
	m_haveExploded = true;

	markForDeletion(); // delete object

	Scene* scene = SceneItem::getScene();

	float3 explosionPosition = getPosition();

	scene->m_mc->damageSphere(explosionPosition, m_blastRadius, 0.5f);

	//Scene::ExplodingLight expLight;
	//expLight.m_expLight.setDiffuseColor(getColor() * 2.0f);
	//expLight.m_expLight.setSpecularColor(float3(1.f, 1.f, 1.f));
	//expLight.m_expLight.setPosition(explosionPosition);
	//expLight.m_expLight.setRadius(5.f);
	//scene->m_explodingLights.push_back(expLight);

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Explode, ClientToServer::Clients);
		msg << explosionPosition;
		msg.send();
	}

	if (isHost())
	{
		// damage worms
		const std::vector<std::shared_ptr<Worm>>& worms = *scene->getGameObjects<Worm>();
		for (size_t i = 0; i < worms.size(); i++)
			worms[i]->damageSphere(explosionPosition, m_blastRadius, (float)m_blastDamage, Client::getInstance()->getClientId());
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
				//giveMineralToPlayer(3);

				//int nrMinerals = (int)ceil(minerals->at(m)->getHealth() / 10.0f);
				//Client::getInstance()->createDrop(minerals->at(m)->getPosition(), nrMinerals);
				//minerals->at(m)->takeDamage(40);

				int nrMinerals = minerals->at(m)->getRemainingShards();
				minerals->at(m)->spawnShards(min(nrMinerals, 5));
				//Client::getInstance()->createDrop(minerals->at(m)->getPosition(), nrMinerals); // TODO: replace to spawn mineral shards
				//minerals->at(m)->takeDamage((int)ceil(minerals->at(m)->getHealth())); // kill
				minerals->at(m)->takeDamage(50); // kill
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
				//powerupBoxes->at(m)->takeDamage(m_blastDamage);

				NetworkPowerupBox box;
				box.networkId = powerupBoxes->at(m)->getNetworkId();
				box.dmg = 50; // hardcoded damage
				box.position = powerupBoxes->at(m)->getCenterPosition();
				box.type = powerupBoxes->at(m)->getPowerupType();

				Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::DamagePowerupBox, box);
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

	if (isHost()) {
		float3 explosionDir;
		const std::vector<std::shared_ptr<DetonableSticky>>* dynamites = scene->getGameObjects<DetonableSticky>();
		for (size_t iDyn = 0; iDyn < dynamites->size(); iDyn++)
		{
			DetonableSticky* dynamite = dynamites->at(iDyn).get();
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

	m_fuseSound.pause();
	m_explosionSound.setPosition(getPosition());
	m_explosionSound.play();

	setExplosionParticles();
}

DirectX::BoundingBox DetonableSticky::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void DetonableSticky::onCollision(GameObject* object)
{
	if (!isHost())
		return; // only host shall apply behaviour
	if (m_isAttached)
		return;
	if (object && object->hasTag(Taggable::Tag_NotSticky))
		return; // objects with tag NotSticky shall be ignored.

	if (object) {
		m_isAttached = true;
		m_attachedToTarget = object->getID();

		float4x4 invMatrix = object->getMatrix().Invert();
		m_attachedLocalPosition = float3::Transform(getPosition(), invMatrix);
		m_attachedLocalRotation = getRotation() * Quaternion::CreateFromRotationMatrix(invMatrix);
	}
	else {
		m_isAttached = true;
		m_attachedToTarget = INSTANCE_ID_NULL; // unknown object
	}
}

void DetonableSticky::init(ClientID clientIdOwner)
{
	m_owner = clientIdOwner;

	m_blastForce = 600.f;
	m_blastRadius = 0.85f;
	m_blastDamage = 80;

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Init, ClientToServer::Clients);
		msg << clientIdOwner;
		msg.send();
	}
}

void DetonableSticky::ignite()
{
	m_ignited = true;

	m_fuseSound.play();

	m_fuseParticles = getScene()->createGameObject<ParticleSystem>();
	m_fuseParticles->loadPreset("bombFuse");

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Ignite, ClientToServer::Clients);
		msg.send();
	}
}

void DetonableSticky::update(double dt)
{
	NetworkObjectIdentifier::collectMessages();
	if (isHost())
	{
		if (!m_held) {
			if (m_isAttached && isPhysicsActive())
				physicsActive(false); // disable physics (cant be done during collision event)
			else if (!m_isAttached && !isPhysicsActive())
				physicsActive(true);
		}

		if (isPhysicsActive())
		{
			Transformation::setPosition(getActorPosition());
			Transformation::setRotation(getActorRotation());
		}
		else if (m_isAttached) {
			// if attached to object then physics shouldnt be active
			if (m_attachedToTarget != INSTANCE_ID_NULL) {
				GameObject* attachedTarget = getScene()->getGameObject(m_attachedToTarget).get();
				bool isStickyObject = (attachedTarget && !attachedTarget->hasTag(Taggable::Tag_NotSticky));
				if (isStickyObject) {
					// set position to attached target
					float4x4 targetMatrix = attachedTarget->getMatrix();
					float3 position = float3::Transform(m_attachedLocalPosition, targetMatrix);
					Quaternion rotation = m_attachedLocalRotation * Quaternion::CreateFromRotationMatrix(targetMatrix);
					setPosition(position);
					setRotation(rotation);
				}
				else {
					// Attached object was deleted from scene.
					// detach from object and activate physics.
					physicsActive(true);
					m_isAttached = false;
				}
			}
			else {
				// attached to unknown object.
				// keep attached state.
			}
		}

		{ // sync transform
			m_syncTimer += (float)dt;
			if (m_syncTimer >= m_syncInterval) {
				m_syncTimer -= m_syncInterval;

				bool reliable = false;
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
		m_fuseSound.setPosition(getPosition());

		// fuse updating
		m_fuse.setPosition(Lerp(m_fuseOffset, m_fuseOffset2, 0.f));
		m_fuse.setRotation(Lerp(DirectX::SimpleMath::Quaternion(), m_fuseRotOffset, 0.f));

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

void DetonableSticky::setColor(float3 c)
{
	m_color = c;
}

float3 DetonableSticky::getColor() const
{
	return m_color;
}

ClientID DetonableSticky::getOwner() const
{
	return m_owner;
}

bool DetonableSticky::haveExploded() const
{
	return m_haveExploded;
}

void DetonableSticky::onInternalMessage(int type, DataStream& message)
{
	InternalMessage msgType = static_cast<InternalMessage>(type);
	switch (msgType)
	{
	case InternalMessage::Init: {
		ClientID clientIdOwner;
		message >> clientIdOwner;
		init(clientIdOwner);
		break;
	}
	case InternalMessage::Ignite: {
		ignite();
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


