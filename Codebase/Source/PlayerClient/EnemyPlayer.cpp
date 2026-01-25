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
#include "Dynamite.h"
#include "toolvisual.h"

#include "IOHandler.h" // DEBUG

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

}


EnemyPlayer::EnemyPlayer(I_Player* playerInterface, std::wstring name, float3 pos, DirectX::SimpleMath::Quaternion rot, float3 dir, float3 color, float health, bool isTeammate) :
	PlayerObject(Identifier::GetClassID<EnemyPlayer>(), PhysicsType::Kinematic)
{
	physx::PxFilterData filterData(FilterGroups::ALL, 0, 0, 0);
	physx::PxFilterData queryFilterData(FilterGroups::ALL, FilterGroups::GROUP0, 0, 0);
	attachCapsule(float3(), DirectX::SimpleMath::Quaternion::CreateFromYawPitchRoll(0, 0, DirectX::XM_PIDIV2), 0.1f, 0.15f, float3(0.5f, 0.5f, 0.6f), filterData, queryFilterData);
	setMass(10.0f);
	setActorName("EnemyPlayer");
	physicsActive(true);

	I_PlayerForwarder::setPlayerInterface(playerInterface);

	lerpToPos(pos);
	this->setPosition(pos);
	this->setRotation(rot);
	m_dir = dir;
	m_color = color;
	m_scale = 1.0f;

	//m_meshMineralBag.setPosition(float3(0.f));

	//m_pickaxe.setTransform(this->getPosition(), this->getRotation(), this->getScale());
	//m_pickaxe.setEnemy();
	m_grapplingHook.setEnemy();

	m_headlamp.setLightCookie(m_headlampLightCookie);
	m_headlamp.enableShadowMapping();
	m_headlamp.setVolymetricLight(true);

	m_animated_character.load("Mole.fbx");
	m_animated_character.setColor(m_color);
	m_animated_character.renderOutline(true);
	m_eyeR.load("Mole_Eyes_Normal_R.fbx");
	m_eyeL.load("Mole_Eyes_Normal_L.fbx");
	m_hat.setColor(m_color);
	m_hat.renderOutline(true);
	m_meshMineralBag.setColor(m_color);
	m_meshMineralBag.renderOutline(true);

	setTeammate(isTeammate);

	m_takeDamageSound.setSound("takeDamage");
	m_hitSound.setSound("moleHit");
	m_deathSound.setSound("death");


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
	case PlayerStateMessage::JetpackThruster: {
		bool active;
		message >> active;
		m_system_leftThruster.setEmitingState(active);
		m_system_rightThruster.setEmitingState(active);
		if (active)
			m_sound_jetpackThruster.play();
		else
			m_sound_jetpackThruster.stop();
		break;
	}
	case PlayerStateMessage::JetpackDash: {
		float3 direction;
		message >> direction;
		m_system_leftThrusterDash.lookTo(-direction);
		m_system_leftThrusterDash.burst();
		m_system_rightThrusterDash.lookTo(-direction);
		m_system_rightThrusterDash.burst();
		m_sound_jetpackDash.play();
		break;
	}
	case PlayerStateMessage::DrillFlamer: {
		bool active;
		message >> active;
		m_flamerFlames.setEmitingState(active);
		m_flamerFlames.setEmitingState(active);

		m_flamerIgnite.play();
		if (active)
			m_flamerActive.play();
		else
			m_flamerActive.stop();
		break;
	}
	case PlayerStateMessage::Deposit: {
		bool enabled;
		float3 target;
		message >> enabled >> target;
		m_depositEffect.setIfDepositing(enabled);
		m_depositEffect.setTarget(target);
		break;
	}
	case PlayerStateMessage::UpdateEnemy: {
		UpdateEnemyData data;
		message >> data;
		lerpToPos(data.position);
		setTargetRotation(data.rotation);
		m_activeTool = data.activeTool;
		// TODO: update active weapon
		break;
	}
	case PlayerStateMessage::UpdateAnimation: {
		UINT64 animationEventId; // PlayerStateMachine::EventId
		message >> animationEventId;
		PlayerStateMachine::EventId::Enum animationEvent = (PlayerStateMachine::EventId::Enum)animationEventId;
		StateMachine::triggerEvent(animationEvent);
		break;
	}
	case PlayerStateMessage::RightArmAnimation: {
		int anim; // PlayerStateMachine::Animation::Enum
		float speed;
		int mode; // RightArmAnimMode enum
		message >> anim >> speed >> mode;
		triggerRightArmAnim((PlayerStateMachine::Animation::Enum)anim, speed, (RightArmAnimMode)mode);
		break;
	}
	case PlayerStateMessage::RightArmReset: {
		resetRightArmAnim();
		break;
	}
	case PlayerStateMessage::StartGrappling: {
		float3 pos, dir;
		message >> pos >> dir;
		startGrappling(pos, dir);
		break;
	}
	case PlayerStateMessage::StopGrappling: {
		stopGrappling();
		break;
	}
	}
}

void EnemyPlayer::lerpToPos(float3 pos)
{
	m_targetPos = pos;
}

void EnemyPlayer::setTargetRotation(Quaternion rotation)
{
	m_targetRot = rotation;
}

void EnemyPlayer::setTeammate(bool state)
{
	m_isTeammate = state;
	m_animated_character.getOutline()->setColor(m_color);
	m_animated_character.getOutline()->setThickness(0.005f);
	m_animated_character.getOutline()->hideBehindDepth(!state);
	m_animated_character.getOutline()->setFilledState(false);
	m_meshMineralBag.getOutline()->setColor(m_color);
	m_meshMineralBag.getOutline()->setThickness(0.005f);
	m_meshMineralBag.getOutline()->hideBehindDepth(!state);
	m_meshMineralBag.getOutline()->setFilledState(false);
	m_hat.getOutline()->setColor(m_color);
	m_hat.getOutline()->setThickness(0.005f);
	m_hat.getOutline()->hideBehindDepth(!state);
	m_hat.getOutline()->setFilledState(false);
}

void EnemyPlayer::triggerRightArmAnim(PlayerStateMachine::Animation::Enum anim, float speed, RightArmAnimMode mode)
{
	m_animated_character.setRightArmMode(mode);
	m_animated_character.setRightArmAnimation((int)anim, speed);
}

void EnemyPlayer::resetRightArmAnim()
{
	m_animated_character.resetRightArmAnimation();
}

void EnemyPlayer::startGrappling(float3 pos, float3 dir)
{
	m_grapplingHook.reset(); // reset to not get stuck in recharge
	m_grapplingHook.setStartData(pos, dir);
	m_isGrappling = true;
}

void EnemyPlayer::stopGrappling()
{
	m_isGrappling = false;
}

void EnemyPlayer::drawTools()
{
	Scene* scene = SceneItem::getScene();
	const PlayerData& playerData = I_PlayerForwarder::getPlayerData();

	const PlayerLoadoutInfo& loadout = playerData.loadoutInfo;

	static bool drawMeleeTool = true;
#if DEV_MODE
	if (IO::get()->keyPressed(DirectX::Keyboard::D6))
		drawMeleeTool = !drawMeleeTool;
#endif
	if (m_activeTool == ActiveWeaponTool::MeleeTool && drawMeleeTool)
		ToolVisual::drawStatic(loadout.m_meleeToolType, m_animated_character, playerData.teamColor);

	// Quick fix for not showing held bomb when active tool isn't ExplosiveTool. 
	// Could probably be smarter and more general to work with other explosive tools as well.
	const std::vector<std::shared_ptr<Dynamite>>* dynamites = scene->getGameObjects<Dynamite>();
	for (size_t i = 0; i < dynamites->size(); i++)
	{
		std::shared_ptr<Dynamite> dynamite = dynamites->at(i);
		if (dynamite->getOwner() == this->getClientId())
			dynamite->setVisibility(dynamite->isIgnited() || m_activeTool == ActiveWeaponTool::ExplosiveTool);
	}

	static bool drawMovementTool = true;
#if DEV_MODE
	if (IO::get()->keyPressed(DirectX::Keyboard::D5))
		drawMovementTool = !drawMovementTool;
#endif
	if (drawMovementTool)
		ToolVisual::drawStatic(loadout.m_movementToolType, m_animated_character, playerData.teamColor);
}

void EnemyPlayer::onStateMachineTransition(StateMachineModeId from, StateMachineModeId to, StateMachineEvent event)
{
	const PlayerStateMachine::AnimationData& nextMode = StateMachine::getModeData(to);
	// Set animation
	m_animated_character.setNextAnimation(nextMode.m_animationType, nextMode.m_animationSpeed);
}

void EnemyPlayer::_draw(const float4x4& matrix)
{
	Scene* scene = SceneItem::getScene();
	UINT renderingSpace = DrawableAnimation::RenderingSpace::WorldSpace;
	m_animated_character.setRenderingSpace(renderingSpace);

	if (getPosition().z >= 0)
	{
		m_animated_character.getOutline()->setColor(m_color);
		m_animated_character.draw();
		m_eyeR.draw(m_animated_character.getBoneMatrix(24));
		m_eyeL.draw(m_animated_character.getBoneMatrix(21));
		m_hat.draw(m_animated_character.getBoneMatrix(13));
		m_meshMineralBag.draw(m_animated_character.getBoneMatrix(75));

		//m_pickaxe.draw();
		if (m_grapplingHook.getHookState() != GrapplingHook::HookState::Hook_Inactive)
			m_grapplingHook.draw();
	

		drawTools();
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

	// Drill: particles
	m_flamerFlames.draw();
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
	m_sound_jetpackThruster.setSound("jetpackThruster");
	m_sound_jetpackDash.setSound("jetpackDash");

	// init drill flamer
	if (!m_flamerFlames.isLinked() && SceneItem::isLinked()) {
		m_flamerFlames.link(SceneItem::getScene());
		m_flamerFlames.loadPreset("flamerFlames");
		m_flamerFlames.lookTo(getForward());
		m_flamerFlames.setEmitingState(false);
	}
	m_flamerIgnite.setSound("flamethrowerIgnite");
	m_flamerActive.setSound("flamethrowerActive");

	const PlayerData& playerData = I_PlayerForwarder::getPlayerData();
	m_hat.load(hatModelNames[(int)playerData.loadoutInfo.m_hatType]);
}

void EnemyPlayer::_update(float dt)
{
	PlayerStateMachine::AnimationStateMachine::updatePlayerAnimationStateMachine(m_animated_character.isOngoing());
	m_animated_character.update(dt);

	// interpolate to target position
	float3 position = getPosition() + (m_targetPos - getPosition()) * (1.f - pow(0.000001f, dt)); // move towards target (smooth and non-linear transition)
	setPosition(position);

	// update target rotation
	setRotation(m_targetRot);
	float3 viewForward = Normalize(float3::Transform(float3(0, 0, 1), float4x4::CreateFromQuaternion(m_targetRot)));
	lookTo(Normalize(viewForward * float3(1, 0, 1))); // look to horizontal forward

	m_animated_character.setPosition(this->getPosition());
	float3 headEuler = VectorToEulerAngles(viewForward);
	{ // set head rotation
		float limitXRotation = 0.30f;
		headEuler.x = Clamp(headEuler.x, limitXRotation * -DirectX::XM_PI / 2, limitXRotation * DirectX::XM_PI / 2);
		float4x4 headMat = DirectX::SimpleMath::Matrix::CreateFromAxisAngle(float3(1.0f, 0.0f, 0.0f), -headEuler.x);
		m_animated_character.moveBone(m_playerHeadBone, headMat);
	}
	m_animated_character.setYawPitchRoll(headEuler.y, 0, headEuler.z);
	m_animated_character.setScale(m_scale);

	// Headlamp
	static bool drawHeadlamp = true;
#if DEV_MODE
	if (IO::get()->keyPressed(DirectX::Keyboard::D8))
		drawHeadlamp = !drawHeadlamp;
#endif
	if (drawHeadlamp)
		m_headlamp.draw();

	// Grappling Hook
	float3 grapplingPosition = m_animated_character.getBonePosition(74);
	m_grapplingHook.setPosition(grapplingPosition);
	if (m_isGrappling)
		m_grapplingHook.activate();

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

	{ // Drill Flamer
		{ // particles
			float4x4 headMatrix = m_animated_character.getBoneMatrix(13);
			float3 headPos = headMatrix.Translation();
			float4 dir = float4::Transform(float4(0, 0, 1, 0), headMatrix);
			float3 offset = getUp() * 0.3f + getRight() * 0.3f;
			m_flamerFlames.setPosition(getPosition() + offset);
			m_flamerFlames.lookTo(float3(dir));
			m_flamerFlames.update(dt);
		}
		{ // sound
			m_flamerIgnite.setPosition(getPosition());
			m_flamerActive.setPosition(getPosition());
		}
	}

	// Headlamp
	float4x4 headMatrix = m_animated_character.getBoneMatrix(13);
	float3 headPos = headMatrix.Translation();

	float4 dir = float4::Transform(float4(0, 0, 1, 0), headMatrix);
	m_headlamp.setPosition(headPos + (float3(dir) * 0.1f) + (this->getUp() * 0.04f));
	m_headlamp.setDirection(float3(dir));

	// mineral bag
	// find this player's data
	int inventory = getBagScore();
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
		m_meshMineralBag.load("bag.fbx");
		//m_meshMineralBag.load(m_mineralBagMeshNames[currentIndex]);
		m_activeMineralBag = currentIndex;
	}

	// mineral deposit effect
	float3 depositEffectPos = float3(0, 0.5f, -0.25f); // local position
	depositEffectPos = float3::Transform(depositEffectPos, m_animated_character.getMatrix());
	m_depositEffect.setPosition(depositEffectPos);
	m_depositEffect.update(dt);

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
	if (isAlive()) {
		Taggable::removeTag(Taggable::Tag_NotSticky);
	}
	else {
		Taggable::attachTag(Taggable::Tag_NotSticky);
	}
}

DirectX::BoundingBox EnemyPlayer::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

void EnemyPlayer::onHealthChanged(float previousHealth)
{
	float damage = previousHealth - getHealth();
	if (damage > 0) {

		m_takeDamageSound.setPosition(getPosition());
		m_takeDamageSound.play();
		m_hitSound.setPosition(getPosition());
		m_hitSound.play();

        //Create damage particles
		std::shared_ptr<ParticleSystem> damageParticles = getScene()->createGameObject<ParticleSystem>();
		damageParticles->setPosition(this->getPosition());
		damageParticles->loadPreset("playerDamage");
		damageParticles->burst();
		damageParticles->markForDeletion();

        // Trigger damaged animation
        StateMachine::triggerEvent(PlayerStateMachine::EventId::OnDamage);
	}
}

void EnemyPlayer::onDeath()
{
	physicsActive(false);
	m_deathSound.setPosition(getPosition());
	m_deathSound.play();

    // Trigger death animation
    StateMachine::triggerEvent(PlayerStateMachine::EventId::OnDeath);
}

void EnemyPlayer::onRespawn(float3 position)
{
	physicsActive(true);
	lerpToPos(position);
	setPosition(position);

    // Trigger respawn animation
    StateMachine::triggerEvent(PlayerStateMachine::EventId::OnRespawn);
}

void EnemyPlayer::onKnockback(float3 knockback)
{
	float3 starDirection = knockback;
	starDirection.y = 0.0f;
	starDirection.Normalize();
	starDirection.y = sqrtf(2.0f);

	float theta = -DirectX::XM_PI / 3.5f;
	starDirection.x = starDirection.x * cosf(theta) - starDirection.z * sinf(theta);
	starDirection.z = starDirection.x * sinf(theta) + starDirection.z * cosf(theta);

	std::shared_ptr<ParticleSystem> starParticles = getScene()->createGameObject<ParticleSystem>();
	starParticles->setPosition(this->getPosition() + float3(0.0f, 0.1f, 0.0f));
	starParticles->lookTo(starDirection);
	starParticles->loadPreset("stars");
	starParticles->burst();
	starParticles->markForDeletion();
}


