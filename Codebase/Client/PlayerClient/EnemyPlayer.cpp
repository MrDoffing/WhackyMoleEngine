#include "pch.h"
#include "EnemyPlayer.h"
#include "Graphics.h"
#include "Camera.h"
#include "Physics.h"
#include "Scene.h"
#include "AnimatedModel.h"

#include "Mineral.h"
#include "MineralShard.h"
#include "DepositStation.h"

#include "IOHandler.h" // DEBUG

void EnemyPlayer::setUpAnimationIds()
{
	////Mole mapping 
	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::OTPose] = 0;
	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::Die] = 1;
	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::Falling] = 2;
	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::Grapple] = 3;
	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::Idle] = 4;
	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::IdleNoseScratch] = 5;
	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::Jump] = 6;
	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::Landing] = 7;
	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::JumpStart] = 8;
	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::Dig] = 9;
	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::No] = 10;
	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::Yes] = 11;
	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::Pose] = 12;
	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::Sprint] = 13;
	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::TakeDamage] = 14;
	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::Wave] = 15;
	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::Dance] = 16;

	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::Throw] = -2;
	netAnimEnumToId[NetShared::AnimationEvent::AnimationType::Deposit] = -1;


	//Mole Bone mapping 
	/*	Root body 0
		Head 1
		Hat 4
		Left shoulder 5
		Left upper leg 9
		Right shoulder 12
		Right upper leg 17
		Right upper arm 13
		Right Lower Arm 14
		Right hand 15
		Left Hand 8
		Root/Pickaxe 16

	*/
}

void EnemyPlayer::initMineralBagParticleSystem()
{
	if (!isLinked())
	{
		ErrorLogger::logError("Enemy not linked to scene");
		return;
	}
	m_mineralBagParticleSystem = SceneItem::getScene()->createGameObject<ParticleSystem>();
	m_mineralBagParticleSystem->loadPreset("InventoryBagLeak");
	m_mineralBagParticleSystem->setEmitingState(false);

	for (int i = 0; i < m_mineralBagParticleSystem->getCacheCount(); i++) // iterate caches
	{
		std::shared_ptr<ParticleCache> cache = m_mineralBagParticleSystem->getCache(i);
		if (cache.get())
		{
			ParticleDescription& desc = cache->getDescription();
			desc.colors = Mineral::s_mineralColors;
		}
	}

}

void EnemyPlayer::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (Event_PowerupEffect::getEventID() == id) {
		const Event_PowerupEffect* data = static_cast<const Event_PowerupEffect*>(e);
		bool isEnemyClient = (getServerId() == data->clientId);
		if (isEnemyClient) {
			m_powerupStates[data->type] = data->isActivated;
		}
	}
}


EnemyPlayer::EnemyPlayer(ClientID id, std::string name, float3 pos, DirectX::SimpleMath::Quaternion rot, float3 dir, float3 color, float health) : GameObject(Identifier::GetClassID<EnemyPlayer>(), PhysicsType::Kinematic)
{
	physx::PxFilterData filterData(FilterGroups::ALL, 0, 0, 0);
	physx::PxFilterData queryFilterData(FilterGroups::ALL, FilterGroups::GROUP0, 0, 0);
	attachCapsule(float3(), DirectX::SimpleMath::Quaternion::CreateFromYawPitchRoll(0, 0, DirectX::XM_PIDIV2), 0.1f, 0.15f, float3(0.5f, 0.5f, 0.6f), filterData, queryFilterData);
	setMass(10.0f);
	setActorName("EnemyPlayer");
	physicsActive(true);

	m_serverId = id;
	m_name = name;
	m_targetPos = pos;
	this->setPosition(pos);
	this->setRotation(rot);
	m_dir = dir;
	m_color = color;
	m_scale = 1.0f;
	m_health = health;

	m_meshMineralBag.setPosition(float3(0.f));

	//m_pickaxe.setTransform(this->getPosition(), this->getRotation(), this->getScale());
	//m_pickaxe.setEnemy();
	m_grapplingHook.setEnemy();

	m_headlamp.setLightCookie(m_headlampLightCookie);
	m_headlamp.enableShadowMapping();
	m_headlamp.setVolymetricLight(true);

	m_animated_character.load("Mole.fbx");
	m_animated_character.setPlayerSpecificImplementation(true);
	setUpAnimationIds();
	m_animated_character.renderOutline(true);
	//m_mesh_character.load("PlayerNeutral.fbx");
	//m_mesh_character.renderOutline(true);

	if (Client::getInstance()->m_teams && Client::getInstance()->m_playerColor == m_color)
	{
		setTeammate(true);
	}
	else
		setTeammate(false);

	m_takeDamageSound.setSound("squeak");
	m_deathSound.setSound("dogtoy");
	m_quickPickDigSound.setSound("ChainsawActive");
	m_quickPickDigSound.setCulling(false);
	m_quickPickIdleSound.setSound("ChainsawIdle");
	m_quickPickIdleSound.setCulling(false);

	EventListener::attach<Event_PowerupEffect>();
}

EnemyPlayer::~EnemyPlayer()
{
	if (m_mineralBagParticleSystem.get()) {
		m_mineralBagParticleSystem->setEmitingState(false);
		m_mineralBagParticleSystem->markForDeletion();
	}
}

void EnemyPlayer::onPlayerStateMessage(PlayerStateMessage messageType, DataStream& message) {
	switch (messageType)
	{
	case PlayerStateMessage::JetpackThruster:
		bool active;
		message >> active;
		m_system_leftThruster.setEmitingState(active);
		m_system_rightThruster.setEmitingState(active);
		if (active)
			m_sound_jetpackThruster.play(true);
		else
			m_sound_jetpackThruster.stop();
		break;
	case PlayerStateMessage::JetpackDash:
		float3 direction;
		message >> direction;
		m_system_leftThrusterDash.lookTo(-direction);
		m_system_leftThrusterDash.burst();
		m_system_rightThrusterDash.lookTo(-direction);
		m_system_rightThrusterDash.burst();
		m_sound_jetpackDash.play();
		break;
	}
}

void EnemyPlayer::setDig(bool state)
{
	m_digging = state;
}

void EnemyPlayer::setDepositing(bool state)
{
	m_depositEffect.setIfDepositing(state);
}

void EnemyPlayer::setDepositTarget(float3 target)
{
	m_depositEffect.setTarget(target);
}

void EnemyPlayer::startGrapple(bool state, float3 pos, float3 dir)
{
	m_grapplingData.startGrapple = state;
	m_grapplingData.grapplePos = pos;
	m_grapplingData.grappleDir = dir;
}

void EnemyPlayer::stopGrapple(bool state)
{
	m_grapplingData.stopGrapple = state;
}

void EnemyPlayer::lerpToPos(float3 pos)
{
	m_targetPos = pos;
}

void EnemyPlayer::jumpToPos(float3 pos)
{
	m_targetPos = pos;
	this->setPosition(pos);
}

void EnemyPlayer::setTargetRotation(Quaternion rotation)
{
	m_targetRot = rotation;
}

void EnemyPlayer::playQuickPickSound(bool digging)
{
	if (digging)
	{
		m_quickPickIdleSound.stop();
		m_quickPickDigSound.play(true);
		m_quickPickDigSound.setPosition(getPosition());
	}
	else
	{
		m_quickPickDigSound.stop();
		m_quickPickIdleSound.play(true);
		m_quickPickIdleSound.setPosition(getPosition());
	}
}

void EnemyPlayer::pauseQuickPickSound()
{
	if (m_quickPickIdleSound.isPlaying())
		m_quickPickIdleSound.stop();

	if (m_quickPickDigSound.isPlaying())
		m_quickPickDigSound.stop();
}

ClientID EnemyPlayer::getClientID() const
{
	return m_serverId;
}

void EnemyPlayer::setTeammate(bool state)
{
	if (Client::getInstance()->m_gameState == ClientGameState::spectateGame)
	{
		m_isTeammate = true;
		m_animated_character.getOutline()->setColor(m_color);
		m_animated_character.getOutline()->setThickness(0.005f);
		m_animated_character.getOutline()->hideBehindDepth(false);
		m_animated_character.getOutline()->setFilledState(false);
	}
	else
	{
		m_isTeammate = state;
		m_animated_character.getOutline()->setColor(m_color);
		m_animated_character.getOutline()->setThickness(0.005f);
		m_animated_character.getOutline()->hideBehindDepth(!state);
		m_animated_character.getOutline()->setFilledState(false);
	}
}

bool EnemyPlayer::isTeammate() const
{
	return m_isTeammate;
}

void EnemyPlayer::setAnimation(NetShared::AnimationEvent animation)
{
	int currentId = m_animated_character.getCurrentAnimationId();
	int mixId = m_animated_character.getMixAnimationId();
	int id = -1;
	id = netAnimEnumToId[animation.type]; //Translate the network enum index to the index in the animaions vector in the animated model  

	if (id == -2)
	{
		m_animated_character.setAnimation(4, animation.animationSpeed);
		return;
	}
	else if (currentId != id && id != -1 && currentId != 14 && currentId != 8
		|| (currentId == 14 && id == 14) || (id == 9 && mixId != 9)
		)
	{
		m_animated_character.setNextAnimation(id, animation.animationSpeed);
	}

	if (currentId == NetShared::AnimationEvent::AnimationType::Sprint && id == NetShared::AnimationEvent::AnimationType::Sprint)
	{
		m_animated_character.setNextAnimation(id, animation.animationSpeed);
	}
}

void EnemyPlayer::startDigAnimation()
{
	//m_pickaxe.startAnimation(true);
}

void EnemyPlayer::takeDamage(float newHealth, float distanceToPlayer)
{
	if (newHealth < m_health)
	{
		//Damage taken
		AudioController* ac = AudioController::getInstance();
		Scene* scene = getScene();

		float3 cameraPos = Graphics::getInstance()->getActiveCamera().getPosition();
		float obstruction = scene->m_mc->measureWallThickness(getPosition(), cameraPos);

		if (newHealth <= 0.f)
		{
			m_deathSound.setPosition(getPosition());
			m_deathSound.play();
		}
		else
		{
			m_takeDamageSound.setPosition(getPosition());
			m_takeDamageSound.play();

			//Take damage animation // m_currentAnimation does not get set in playerClient
			NetShared::AnimationEvent animation;
			animation.playerId = getServerId();
			animation.type = NetShared::AnimationEvent::AnimationType::TakeDamage;
			animation.animationSpeed = 1.0f;
			setAnimation(animation);
		}

		//Create damage particles (should work in theory)
		std::shared_ptr<ParticleSystem> damageParticles = getScene()->createGameObject<ParticleSystem>();
		damageParticles->setPosition(this->getPosition());
		damageParticles->loadPreset("playerDamage");
		damageParticles->burst();
		damageParticles->markForDeletion();
	}
	m_health = newHealth;
}

void EnemyPlayer::takeDamage(float damage)
{
	m_health = max(m_health - damage, 0);

	//Damage taken
	AudioController* ac = AudioController::getInstance();
	Scene* scene = getScene();

	float3 cameraPos = Graphics::getInstance()->getActiveCamera().getPosition();
	float obstruction = scene->m_mc->measureWallThickness(getPosition(), cameraPos);

	if (m_health <= 0.f)
	{
		m_deathSound.setPosition(getPosition());
		m_deathSound.play();
	}
	else
	{
		m_takeDamageSound.setPosition(getPosition());
		m_takeDamageSound.play();

		//Take damage animation // m_currentAnimation does not get set in playerClient
		NetShared::AnimationEvent animation;
		animation.playerId = getServerId();
		animation.type = NetShared::AnimationEvent::AnimationType::TakeDamage;
		animation.animationSpeed = 1.0f;
		setAnimation(animation);
	}

	//Create damage particles (should work in theory)
	std::shared_ptr<ParticleSystem> damageParticles = getScene()->createGameObject<ParticleSystem>();
	damageParticles->setPosition(this->getPosition());
	damageParticles->loadPreset("playerDamage");
	damageParticles->burst();
	damageParticles->markForDeletion();
}

void EnemyPlayer::_draw(const float4x4& matrix)
{
	Scene* scene = SceneItem::getScene();
	UINT renderingSpace = DrawableAnimation::RenderingSpace::WorldSpace;
	if (scene->m_mc->isScannerActive() && scene->getPlayer().isPowerupActive(PowerupType::EnemyOnScanner) && !m_isTeammate)
		renderingSpace |= DrawableAnimation::RenderingSpace::ScanningSpace;
	m_animated_character.setRenderingSpace(renderingSpace);

	if (getPosition().z >= 0)
	{
		m_animated_character.getOutline()->setColor(m_color);
		m_animated_character.draw();

		//m_pickaxe.draw();
		if (m_grapplingHook.getHookState() != GrapplingHook::HookState::Hook_Inactive)
			m_grapplingHook.draw();
		m_headlamp.draw();
		m_meshMineralBag.draw(m_animated_character.getMatrix());
	}
	else
	{
		m_animated_character.draw(); // To keep drawing the model on the death spot

	}

	{ // Jetpack: particles
		m_system_leftThruster.draw();
		m_system_rightThruster.draw();
		m_system_leftThrusterDash.draw();
		m_system_rightThrusterDash.draw();
	}
}

void EnemyPlayer::initialize(Scene* sc)
{
	m_grapplingHook.link(sc);

	// mineral deposit effect
	m_depositEffect.link(getScene());
	m_depositEffect.init();

	initMineralBagParticleSystem();

	// init jetpack
	if (!m_system_leftThruster.isLinked() && SceneItem::isLinked()) {
		m_system_leftThruster.link(SceneItem::getScene());
		m_system_leftThruster.loadPreset("jetpackThruster");
		m_system_leftThruster.lookTo(float3::Down);
		m_system_leftThruster.setEmitingState(false);
	}
	if (!m_system_rightThruster.isLinked() && SceneItem::isLinked()) {
		m_system_rightThruster.link(SceneItem::getScene());
		m_system_rightThruster.loadPreset("jetpackThruster");
		m_system_rightThruster.lookTo(float3::Down);
		m_system_rightThruster.setEmitingState(false);
	}
	if (!m_system_leftThrusterDash.isLinked() && SceneItem::isLinked()) {
		m_system_leftThrusterDash.link(SceneItem::getScene());
		m_system_leftThrusterDash.loadPreset("jetpackThrusterDash");
		m_system_leftThrusterDash.lookTo(float3::Down);
	}
	if (!m_system_rightThrusterDash.isLinked() && SceneItem::isLinked()) {
		m_system_rightThrusterDash.link(SceneItem::getScene());
		m_system_rightThrusterDash.loadPreset("jetpackThrusterDash");
		m_system_rightThrusterDash.lookTo(float3::Down);
	}
	m_sound_jetpackThruster.setSound("thruster");
	m_sound_jetpackThruster.setVolume(1.2f);
	m_sound_jetpackDash.setSound("thrusterDash");
	m_sound_jetpackDash.setVolume(5.f);
	m_sound_jetpackDash.setPitch(3.f);
}

void EnemyPlayer::update(double dt)
{
	m_timeSinceDeposit += (float)dt;

	if (m_timeSinceDeposit < 0.5f)
	{
		m_depositEffect.setPosition(getPosition() - float3(0, 0.2f, 0));
		m_depositEffect.update(dt);
	}
	else
		m_depositEffect.setIfDepositing(false);

	m_animated_character.update(dt);

	if (m_hit)
	{
		m_color = float3(1.0f, 0.f, 0.f);
		m_timer -= (3.0f * (float)dt);

		if (m_timer < 0)
		{
			m_hit = false;
			m_timer = 1.f;
		}
	}

	// interpolate to target position
	float3 position = getPosition() + (m_targetPos - getPosition()) * (1.f - pow(0.000001f, (float)dt)); // move towards target (smooth and non-linear transition)
	setPosition(position);

	// update target rotation
	setRotation(m_targetRot);
	float3 viewForward = Normalize(float3::Transform(float3(0, 0, 1), float4x4::CreateFromQuaternion(m_targetRot)));
	lookTo(Normalize(viewForward * float3(1, 0, 1))); // look to horizontal forward

	m_animated_character.setPosition(this->getPosition() + float3(0, -0.33f, 0));
	float3 euler = VectorToEulerAngles(viewForward);
	float limitXRotation = 0.30f;
	euler.x = Clamp(euler.x, limitXRotation * -DirectX::XM_PI / 2, limitXRotation * DirectX::XM_PI / 2);

	if (lastY != euler.x && abs(euler.x) > 0)
	{

		float4x4 mat = DirectX::SimpleMath::Matrix::CreateFromAxisAngle(float3(1.0f, 0.0f, 0.0f), -euler.x);
		m_animated_character.moveBone(1, mat);
	}
	lastY = euler.x;
	m_animated_character.setYawPitchRoll(euler.y, 0, euler.z);
	m_animated_character.setScale(m_scale);

	// Grappling Hook
	float3 grapplingPosition = m_animated_character.getBonePosition(8);
	m_grapplingHook.setPosition(grapplingPosition);

	if (m_grapplingData.startGrapple)
	{
		if (m_grappling == false)
			m_grapplingHook.reset(); // reset grappling hook on throw (ensures the grapple doesn't go on cooldown for enemy players)
		m_grappling = true;
		m_grapplingHook.setStartData(m_grapplingData.grapplePos, m_grapplingData.grappleDir);
	}
	if (m_grapplingData.stopGrapple)
	{
		m_grappling = false;
	}

	if (m_grappling)
	{
		m_grapplingHook.activate();
	}

	{ // Jetpack
		{ // particles
			float3 horForward = getForward();
			float3 horRight = getRight();
			float3 horUp = getUp();
			float4x4 objectMat(horRight, horUp, horForward);
			const float3 thrusterLocalOffsetLeft(-0.1f, -0.1f, -0.1f);
			const float3 thrusterLocalOffsetRight(0.1f, -0.1f, -0.1f);
			const float3 thrusterOffsetLeft = float3::Transform(thrusterLocalOffsetLeft, objectMat);
			const float3 thrusterOffsetRight = float3::Transform(thrusterLocalOffsetRight, objectMat);
			m_system_leftThruster.setPosition(getPosition() + thrusterOffsetLeft);
			m_system_leftThruster.update(dt);
			m_system_rightThruster.setPosition(getPosition() + thrusterOffsetRight);
			m_system_rightThruster.update(dt);
			m_system_leftThrusterDash.setPosition(getPosition() + thrusterOffsetLeft);
			m_system_leftThrusterDash.update(dt);
			m_system_rightThrusterDash.setPosition(getPosition() + thrusterOffsetRight);
			m_system_rightThrusterDash.update(dt);
		}
		{ // sound
			m_sound_jetpackThruster.setPosition(getPosition());
			m_sound_jetpackDash.setPosition(getPosition());
		}
	}

	// Headlamp
	float4x4 headMatrix = m_animated_character.getBoneMatrix(4);
	float3 headPos = headMatrix.Translation();

	float4 dir = float4::Transform(float4(0, 0, 1, 0), headMatrix);
	m_headlamp.setPosition(headPos + (float3(dir) * 0.1f) + (this->getUp() * 0.04f));
	m_headlamp.setDirection(float3(dir));

	// mineral bag
	// find this player's data
	int inventory = -1;
	ServerToClient::ScoreBoardData playerStats;
	if (Client::getInstance()->getPlayerStatsFromID(m_serverId, playerStats))
		inventory = playerStats.inventory;

	int currentIndex;
	if (inventory > 49)
	{
		currentIndex = 2;
		m_mineralBagParticleSystem->setEmitingState(true); // start particle system

		float3 offset = float3(0.f, 0.4f, -0.2f);

		offset = float3::Transform(offset, m_animated_character.getMatrix());
		m_mineralBagParticleSystem->setPosition(offset);

		for (int i = 0; i < m_mineralBagParticleSystem->getCacheCount(); i++) // iterate caches
		{
			std::shared_ptr<ParticleCache> cache = m_mineralBagParticleSystem->getCache(i);
			if (cache.get())
			{
				ParticleDescription& desc = cache->getDescription();
				desc.velocityDirection = -m_animated_character.getForward() + m_animated_character.getUp() * 0.5f;
			}
		}
	}
	else if (inventory > 14)
	{
		currentIndex = 1;
		m_mineralBagParticleSystem->setEmitingState(false); // end particle system
	}
	else
	{
		currentIndex = 0;
		m_mineralBagParticleSystem->setEmitingState(false);
	}

	// load correct mesh if need updating
	if (currentIndex != m_activeMineralBag)
	{
		m_meshMineralBag.load(m_mineralBagMeshNames[currentIndex]);
		m_activeMineralBag = currentIndex;
	}

	// mineral deposit effect
	float3 depositEffectPos = float3(0, 0.5f, -0.25f); // local position
	depositEffectPos = float3::Transform(depositEffectPos, m_animated_character.getMatrix());
	m_depositEffect.setPosition(depositEffectPos);
	m_depositEffect.update(dt);

	// Power up effects
	if (m_powerupStates[(size_t)PowerupType::FastPick])
		playQuickPickSound(m_digging);
	else
		pauseQuickPickSound();

	m_grapplingHook.update(dt);

	//m_clusterBombTimer -= dt; //Prepared for the future
	//if (m_clusterBombTimer > 0.0)
	//	//Do something
	//else
	//	//Dont do something

	//m_infiniteGrappleTimer -= dt;
	//if (m_infiniteGrappleTimer > 0.0)
	//	//Do something
	//else
	//	//Dont do something
	//m_enemyOnScannerTimer -= dt;

	//if(m_enemyOnScannerTimer > 0.f)
	//	// do something
	//else
	//	// dont something

	// Dead bodies shall not be sticky
	if (m_health <= 0.f && !Taggable::hasTag(Taggable::Tag_NotSticky)) {
		Taggable::attachTag(Taggable::Tag_NotSticky);
	}
	else if (Taggable::hasTag(Taggable::Tag_NotSticky)) {
		Taggable::removeTag(Taggable::Tag_NotSticky);
	}
}

DirectX::BoundingBox EnemyPlayer::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void EnemyPlayer::setColor(float3 color)
{
	m_color = color;
	m_animated_character.setColor(color);
	m_animated_character.getOutline()->setColor(color);
}

float3 EnemyPlayer::getColor() const
{
	return m_color;
}

std::string EnemyPlayer::getPlayerName() const
{
	return m_name;
}

ClientID EnemyPlayer::getServerId()
{
	return m_serverId;
}

void EnemyPlayer::setHit(bool hit)
{
	m_hit = hit;
}

GameObject* EnemyPlayer::getObject()
{
	return static_cast<GameObject*>(this);
}

float EnemyPlayer::getMaxHealth() const
{
	return 100.0f;
}

float EnemyPlayer::getHealth() const
{
	return m_health;
}

int EnemyPlayer::getBagScore() const
{
	return m_scoreInv;
}

int EnemyPlayer::getBankScore() const
{
	return 0;
}

bool EnemyPlayer::isAlive() const
{
	return m_health > 0.f;
}

void EnemyPlayer::dealDamage(float damage, ClientID sourceID, NetShared::DamageType damageType, float3 knockback)
{
	Client::getInstance()->dealDamageToPlayer(getServerId(), damage, sourceID, damageType, knockback);
}

void EnemyPlayer::setScoreInv(int score)
{
	if (m_scoreInv > score)
	{
		m_timeSinceDeposit = 0;

		const std::vector<std::shared_ptr<DepositStation>>* stations = getScene()->getGameObjects<DepositStation>();
		int closest = 0;
		float3 myPos = getPosition();
		for (int i = 1; i < stations->size(); i++)
		{
			if ((myPos - stations->at(i)->getPosition()).Length() < (myPos - stations->at(closest)->getPosition()).Length())
				closest = i;
		}
		m_depositEffect.setTarget(stations->at(closest)->getPosition() + float3(0, 0.2f, 0));
		m_depositEffect.setIfDepositing(true);
	}

	m_scoreInv = score;
}


