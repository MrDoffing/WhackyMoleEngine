#include "pch.h"
#include "NuclearBomb.h"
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
#include "AudioController.h"


void NuclearBomb::setHeld(bool held)
{
	m_held = held;

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::IsHeld, ClientToServer::Clients);
		msg << held;
		msg.send();
	}
}

NuclearBomb::NuclearBomb() : GameObject(Identifier::GetClassID<NuclearBomb>(), PhysicsType::Dynamic)
{
	InitPhysics();

	m_mesh.load("Bomb.fbx");
	m_mesh.setScale(m_scale);

	m_fuse.load("Bomb_fuse.fbx");
	m_fuse.setPosition(m_fuseOffset);
	m_fuse.setScale(m_scale);

	m_explosionSound.setSound("big_explosion");
	m_explosionSound.setPitch(0.6f);
	m_explosionSound.setOcclusionMuffle(0.5f, 0.5f);
	m_explosionSound.setSoundAttenuation(exponentialAttenuation, 0.3f, 5.0f, true, 1.0f, 0.0f, 1.0f, 15.0f);

	m_color = float3(1);

	Taggable::attachTag(Tag::Tag_Pushable);
	Taggable::attachTag(Tag::Tag_TerrainCollision);
}

NuclearBomb::~NuclearBomb()
{
	if (m_explosionParticles.get())
		m_explosionParticles->markForDeletion();

	if (m_fuseParticles.get()) {
		m_fuseParticles->setEmitingState(false); // stop emitting
		m_fuseParticles->markForDeletion();
	}
}

void NuclearBomb::setMeshName(std::string name)
{
	m_mesh.load(name);
}

void NuclearBomb::setParticleName(std::string name)
{
	m_particleName = name;
}

void NuclearBomb::InitPhysics()
{
	float3 material(5, 5, 0.7f);
	physx::PxFilterData filterData(FilterGroups::ALL, 0, 0, 0);
	physx::PxFilterData queryFilterData(FilterGroups::GROUP1 | FilterGroups::GROUP3, 0, 0, 0);
	bool isTriggerShape = true;
	attachSphere(float3(), DirectX::SimpleMath::Quaternion(), m_scale * m_meshRadius, material, false, false, isTriggerShape, filterData, queryFilterData);
	setMass(100);
}

void NuclearBomb::updateBuildup(double dt)
{
	m_blastBuildupTimer += (float)dt;
	float blastProc = m_blastBuildupTimer / m_blastBuildupDuration;

	/*
	* Animation: pulse buildup
	* Animation will build up a pulse effect for the duration of 'm_blastBuildupDuration'. After the duration the animation will pulse at the same rate.
	* Note: Need to calculate pulse speed and pulse offset to match with the pulse buildup when switching.
	* Desmos: https://www.desmos.com/calculator/dvgtbxvepy
	*/
	const float buildup = 3.6f; // determines how fast the pulses builds up in speed. 1 => no buildup.
	const float spacing = 4.f; // determines the spacing between each pulse. 1 => smooth cos curve, high value => spikes.
	auto animFuncB = [](float X, float I) { return pow(X + 1.f, I); }; // buildup equation
	auto animFuncC = [](float X, float I, float Offset) { return X * I * pow(1.f + 1.f, I - 1.f) + Offset; }; // constant equation (linear)
	auto animFunc = [](float X, float S) { return pow(0.5f - cos(X * 3.1415f * 2.f) * 0.5f, S); }; // pulse equation
	// Buildup anim
	float animBX = animFuncB(blastProc, buildup);
	float animB = animFunc(animBX, spacing);
	// Constant anim
	float animCOffset = animFuncB(1, buildup) - animFuncC(1, buildup, 0.f);
	float animCX = animFuncC(blastProc, buildup, animCOffset);
	float animC = animFunc(animCX, spacing);

	float anim = (blastProc < 1.f ? animB : animC); // switch between buildup and constant pulse
	float animX = (blastProc < 1.f ? animBX : animCX);
	if (blastProc < 1.f) {
		// buildup
		m_mesh.setScale(m_scale * Lerp<float>(1.f, 1.2f, anim));
		m_mesh.setColor(float3::One * Lerp<float>(1.f, 20.f, anim)); // white flash
		m_fuse.setScale(m_scale * Lerp<float>(1.f, 1.2f, anim));
	}
	else {
		// constant
		m_mesh.setScale(m_scale * Lerp<float>(1.f, 1.25f, anim));
		m_mesh.setColor(Lerp<float3>(float3::One, float3(10, 0, 0), anim)); // red flash
		m_fuse.setScale(m_scale * Lerp<float>(1.f, 1.25f, anim));
	}

	if (int(animX) - int(m_preAnimX) >= 1) {
		m_preAnimX = animX;
		std::string tickSound = (m_tickFlipBit ? "tick" : "tock");
		float tickPitch = Lerp<float>(0.75f, 1.25f, Clamp<float>(blastProc, 0, 1));
		float tickVolume = Lerp<float>(2.f, 4.f, Clamp<float>(blastProc, 0, 1));
		AudioController::getInstance()->quickPlay3D(tickSound, getPosition(), tickVolume, tickPitch);
		m_tickFlipBit = !m_tickFlipBit;
	}
}

void NuclearBomb::setExplosionParticles()
{
	if (m_explosionParticles == nullptr)
	{
		m_explosionParticles = SceneItem::getScene()->createGameObject<ParticleSystem>();
		m_explosionParticles->loadPreset(m_particleName);
	}
	m_explosionParticles->setPosition(getPosition());
	m_explosionParticles->burst();
}

void NuclearBomb::_draw(const float4x4& matrix)
{
	m_mesh.draw(matrix);
	m_fuse.draw(matrix);
}

float NuclearBomb::getExplosionDamageByDistance(float blastRadius, float distanceToExplosion) const
{
	float radius_inner = blastRadius * 0.5f;
	float radius_middle = blastRadius * 0.75f;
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

void NuclearBomb::explode()
{
	if (!m_haveExploded) // if first explosion 
	{
		m_explosionSound.setPosition(getPosition());
		m_explosionSound.play();

		setExplosionParticles();

		if (isHost()) {
			physicsActive(false);
			m_mesh.setVisibility(false);
			m_fuse.setVisibility(false);
		}
	}

	m_ignited = false;
	m_haveExploded = true;

	//markForDeletion(); // delete object

	Scene* scene = SceneItem::getScene();

	// explosion parameters
	const float3 explosionPosition = getPosition();

	// Destroy the terrain
	std::array<float, (UINT8)VoxelSubType::LENGTH> destruction = { 0 };
	scene->m_mc->damageSphere(explosionPosition, m_currentBlastRadius, 0.5f, destruction);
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
				float spawnRadius = m_currentBlastRadius - 0.5f;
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


	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Explode, ClientToServer::Clients);
		msg << explosionPosition;
		msg << m_currentBlastRadius;
		msg.send();
	}

	if (isHost())
	{
		// damage worms
		const std::vector<std::shared_ptr<Worm>>& worms = *scene->getGameObjects<Worm>();
		for (size_t i = 0; i < worms.size(); i++)
			worms[i]->damageSphere(explosionPosition, m_currentBlastRadius, m_blastDamage, Client::getInstance()->getClientId());
	}

	// wake up mineral shards
	const std::vector<std::shared_ptr<MineralShard>>& shards = *scene->getGameObjects<MineralShard>();
	for (size_t i = 0; i < shards.size(); i++)
	{
		float3 toShard = shards[i]->getPosition() - explosionPosition;
		float distance = toShard.Length();
		toShard.Normalize();
		if (distance < m_currentBlastRadius * 2.f) {
			shards[i]->wakeUp();
			//shards[i]->setVelocity(toShard * 1.f);
		}
	}

	// If player is within explosion radius
	float bombDistanceToPlayer = DirectX::SimpleMath::Vector3::Distance(scene->getPlayer().getCenterPosition(), explosionPosition);
	GP::getInstance()->startBombVibration(bombDistanceToPlayer);
	if (bombDistanceToPlayer <= m_currentBlastRadius)
	{
		// Player takes damage based on how close they where to the bomb
		float damage = getExplosionDamageByDistance(m_currentBlastRadius, bombDistanceToPlayer);
		float3 knockbackDir = Normalize(scene->getPlayer().getCenterPosition() - explosionPosition);
		scene->getPlayer().dealDamage(damage, m_owner, NetShared::DamageType::Dynamite, knockbackDir * m_knockbackStrength);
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
			if (bombDistanceToMineral <= m_currentBlastRadius - mineralExplosionErrorPadding)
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
			if (bombDistanceToMineral <= m_currentBlastRadius)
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
		if (bombDistanceToMineral <= m_currentBlastRadius)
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
			if (distToExplosion <= m_currentBlastRadius) {
				float damage = getExplosionDamageByDistance(m_currentBlastRadius, distToExplosion);
				float3 knockback = bot->getBodyPosition() - explosionPosition;
				knockback.Normalize();
				bot->dealDamage(damage, m_owner, NetShared::DamageType::Dynamite, knockback * m_knockbackStrength);
			}
		}
	}

	if (isHost()) {
		float3 explosionDir;
		const std::vector<std::shared_ptr<NuclearBomb>>* dynamites = scene->getGameObjects<NuclearBomb>();
		for (size_t iDyn = 0; iDyn < dynamites->size(); iDyn++)
		{
			NuclearBomb* dynamite = dynamites->at(iDyn).get();
			if (dynamite == this || dynamite->isMarkedForDeletion() || dynamite->getOwner() != m_owner)
				continue; // skip
			explosionDir = dynamite->getPosition() - getPosition();
			if (explosionDir.Length() <= m_currentBlastRadius)
			{
				explosionDir.Normalize();
				dynamite->addForce(explosionDir * m_blastForce);
			}
		}
	}
}

DirectX::BoundingBox NuclearBomb::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void NuclearBomb::onCollision(GameObject* object)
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

void NuclearBomb::init(ClientID clientIdOwner)
{
	m_owner = clientIdOwner;

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Init, ClientToServer::Clients);
		msg << clientIdOwner;
		msg.send();
	}
}

void NuclearBomb::ignite()
{
	m_ignited = true;
	m_blastBuildupTimer = 0.f; // reset

	m_fuseParticles = getScene()->createGameObject<ParticleSystem>();
	m_fuseParticles->loadPreset("bombFuse");

	if (isHost()) {
		ObjectMessage msg = NetworkObjectIdentifier::createInternalMessage((int)InternalMessage::Ignite, ClientToServer::Clients);
		msg.send();
	}
}

void NuclearBomb::update(double dt)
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
	}

	if (m_ignited)
	{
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

		updateBuildup(dt);
	}


	if (isHost())
	{
		if (m_blastBuildupTimer >= m_blastBuildupDuration)
		{
			m_currentExplodeTime += (float)dt;
			if (m_currentExplodeTime >= m_explodeUpdateInterval)
			{
				m_currentExplodeTime -= m_explodeUpdateInterval;
			
				m_currentBlastRadius += m_shockwaveVelocity;
			
				if (m_currentBlastRadius >= m_blastRadius)
				{
					markForDeletion();
				}
			
				explode();
			}
		}
	}


}

void NuclearBomb::setColor(float3 c)
{
	m_color = c;
}

float3 NuclearBomb::getColor() const
{
	return m_color;
}

ClientID NuclearBomb::getOwner() const
{
	return m_owner;
}

bool NuclearBomb::isIgnited() const
{
	return m_ignited;
}

bool NuclearBomb::haveExploded() const
{
	return m_haveExploded;
}

void NuclearBomb::onInternalMessage(int type, DataStream& message)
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
		message >> m_currentBlastRadius;
		setPosition(explosionPosition);
		explode();
		break;
	}
	}
}
