#include "pch.h"
#include "Events.h"
#include "PlayerClient.h"
#include "IOHandler.h"
#include "Graphics.h"
#include "Controls.h"
#include "Scene.h"
#include "ImpenetrableBox.h"
#include "MineralShard.h"
#include "Worm.h"
#include "DecorationObject.h"
#include "Profiler.h"
#include "Color.h"
#include "ErrorLogger.h"

namespace CameraMode
{
	enum { firstPerson = 0, thirdPerson = 2 };
}

PlayerClient::PlayerClient() :
	PlayerObject(Identifier::GetClassID<PlayerClient>(), PhysicsType::Kinematic),
	CharacterController(*static_cast<GameObject*>(this))
{
	// Setup trigger shape. Simulation shader/callbacks dont trigger on character controller shape.
	physx::PxFilterData filterData(FilterGroups::ALL, 0, 0, 0);
	physx::PxFilterData queryFilterData(0, 0, 0, 0); // shall not collide with character controller
	attachCapsule(
		float3(),													  // position
		Quaternion::CreateFromYawPitchRoll(0, 0, DirectX::XM_PIDIV2), // rotation
		0.1f,														  // capsule radius
		0.15f,														  // capsule half height
		float3(0.5f, 0.5f, 0.6f),									  // material
		filterData,													  // filter data
		queryFilterData,											  // query filter data
		true);														  // is trigger shape
	setActorName("PlayerClient");

	m_onGround = false;
	m_landed = false;
	m_characterController = nullptr;

	m_mineralsPerVolumeUnit = MINERALS_PER_VOLUME_UNIT;

	setId();

	setupAnimationStateMachine();

	m_headlamp.setLightCookie(m_headlampLightCookie);

	m_takeDamageSound.setSound("playerTakeDamage");
	m_jumpSound.setSound("jump");
	m_landedSound.setSound("landed");
	m_landedHighSound.setSound("landedHigh");
	m_walkingSound.setSound("walkingDirt");
	m_toolSwappingSound.setSound("toolSwap");
	m_regenHealthSound.setSound("regenHum");
	m_regenHealthSound.setEffects(false);

	attach<PlayerNearDepositStationEvent>();
	attach<KnockBackEvent>();
}

PlayerClient::~PlayerClient()
{
}

void PlayerClient::triggerDigAnim(NetShared::AnimationEvent::AnimationType anim, float speed, RightArmAnimMode mode)
{
	m_animated_character.setRightArmMode(mode);
	m_animated_character.setRightArmAnimation(anim, speed);
}

void PlayerClient::resetDigAnim()
{
	m_animated_character.resetRightArmAnimation();
}

void PlayerClient::_draw(const float4x4& matrix)
{
	if (isAlive())
	{
		//m_pickaxe.draw();
		static bool drawHeadlamp = true;
#if DEV_MODE
		if (IO::get()->keyPressed(DirectX::Keyboard::D7))
			drawHeadlamp = !drawHeadlamp;
#endif
		if (drawHeadlamp)
			m_headlamp.draw();

		if (m_explosionTool && isWeaponActive(ActiveWeaponTool::ExplosiveTool))
			m_explosionTool->draw();
		if (m_movementTool)
			m_movementTool->draw();
		if (m_meleeTool && isWeaponActive(ActiveWeaponTool::MeleeTool))
			m_meleeTool->draw();
	}

	if (Graphics::getInstance()->getActiveCameraIndex() == CameraMode::thirdPerson)
		m_animated_character.draw();

	/* ImGui window to test headlamp properties (DEBUG) */
	//if (ImGui::Begin("Headlamp"))
	//{
	//	float angle = m_headlamp.getAngle();
	//	if (ImGui::SliderAngle("Angle", &angle, 0, 90))
	//		m_headlamp.setAngle(angle);

	//	float falloff = m_headlamp.getFalloffPower();
	//	if (ImGui::SliderFloat("Falloff", &falloff, 0, 10))
	//		m_headlamp.setFalloffPower(falloff);

	//	float intensity = m_headlamp.getIntensity();
	//	if (ImGui::SliderFloat("Intensity", &intensity, 0, 20))
	//		m_headlamp.setIntensity(intensity);
	//}
	//ImGui::End();
}

// Whenever player health gets changed we have to send out that information 
void PlayerClient::sendHealthFeedback(float healthChanged)
{
	// Brief flash when taking damage. Scales with health lost at once
	if (healthChanged < 0.f)
	{
		m_takeDamageSound.play();
		RenderDamageFlashEvent event;
		event.healthChanged = healthChanged;
		event.dispatch();
	}

	// Persistent border while injured. Scales with health missing
	{
		DelegatePlayerHealthEvent event;
		event.currentHealth = getHealth();
		event.maxHealth = getMaxHealth();
		event.dispatch();
	}
}

// Whenever player minerals gets changed we have to send out that information 
void PlayerClient::sendMineralsToHUD()
{
	DelegatePlayerInventoryEvent event;
	event.mineralBank = getBankScore();
	event.mineralInventory = getBagScore();
	event.dispatch();
}

void PlayerClient::onEvent(const Event* e)
{
	EventID id = e->getID();

	if (PlayerNearDepositStationEvent::getEventID() == id)
	{
		const PlayerNearDepositStationEvent* v = static_cast<const PlayerNearDepositStationEvent*>(e);
		float3 target = v->depositStationPosition + float3(0, 0.2f, 0);
		bool depositingChanged = (m_depositEffect.isDepositing() != v->depositing);
		m_depositEffect.setIfDepositing(v->depositing);
		m_depositEffect.setTarget(target);
		if (depositingChanged && m_playerState) {
			// Note: Important not to spam call every frame
			m_playerState->syncDepositEffect(v->depositing, target);
		}
	}
	if (KnockBackEvent::getEventID() == id)
	{
		const KnockBackEvent* data = static_cast<const KnockBackEvent*>(e);
		CharacterController::addForce(data->knockback);
		m_knockbackFrictionTimer = m_knockbackNoFrictionTime;

		/*std::cout << "Knockback, Strength: " << data->knockback.Length() << " ";
		ErrorLogger::logFloat3("Direction", data->knockback);*/
	}
}

void PlayerClient::initPhysicsFilter()
{
	auto actor = m_characterController->getActor();
	const physx::PxU32 numShapes = actor->getNbShapes();	// Should be one, but not taking more chances
	std::vector<physx::PxShape*> shapes;
	shapes.resize(numShapes);
	actor->getShapes(shapes.data(), numShapes);

	physx::PxFilterData filterData;
	filterData.word2 = 1;
	for (unsigned int i = 0; i < numShapes; i++)
	{
		physx::PxShape* shape = shapes[i];
		shape->setSimulationFilterData(filterData);
	}
}

void PlayerClient::onInitilization()
{
	LobbyPlayerInfo* playerInfo = Network::getInstance()->getLobbyManager().getLobby().getLobbyPlayer(Network::getInstance()->getSteamId());
	if (playerInfo == nullptr) {
		LOG_ERROR("PlayerClient didnt find lobby player info.");
	}
	else {
		PlayerState::PlayerData data;
		data.clientId = Network::getInstance()->getClientId();
		data.steamId = playerInfo->m_steamId;
		data.name = playerInfo->m_name;
		data.teamIndex = playerInfo->m_teamIndex;
		data.teamColor = TeamVariables::getTeamColor(playerInfo->m_playerColor).getRGB();
		data.maxHealth = 100.f;
		data.health = 100.f;
		data.scoreBank = 0;
		data.scoreBag = 0;
		data.loadoutInfo = Network::getInstance()->getPlayerLoadoutInfo();

		std::shared_ptr<GameObject> playerState = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_PlayerState);
		m_playerState = static_cast<PlayerState*>(playerState.get());
		m_playerState->initialize(data, this);
		I_PlayerForwarder::setPlayerInterface(m_playerState);

		m_animated_character.setColor(data.teamColor);
	}

	Graphics::getInstance()->setActiveCameraIndex(2);

	m_characterController = Physics::get()->createCharacterController(this, this);
	initPhysicsFilter();

	m_characterController->getActor()->userData = nullptr;
	m_characterController->getActor()->setName("Player");

	m_diggingParticles = SceneItem::getScene()->createGameObject<ParticleSystem>();
	m_diggingParticles->loadPreset("digging");

	m_depositEffect.link(getScene());
	m_depositEffect.init();

	PlayerLoadoutInfo& loadoutInfo = Network::getInstance()->getPlayerLoadoutInfo();
	m_explosionTool = CreateExplosionTool(loadoutInfo.m_explosionToolType);
	m_explosionTool->link(getScene());
	m_explosionTool->onInitilization();
	m_movementTool = CreateMovementTool(loadoutInfo.m_movementToolType, *this, *m_playerState);
	m_movementTool->link(getScene());
	m_movementTool->onInitilization();
	m_meleeTool = CreateMeleeTool(loadoutInfo.m_meleeToolType);
	//m_meleeTool = CreateMeleeTool(MeleeToolType::Drill);
	m_meleeTool->link(getScene());
	m_meleeTool->onInitilization();

	sendHealthFeedback(0);	// init health UI

	// Mole
	m_animated_character.load("Mole.fbx");
	StateMachine::triggerEvent(StateMachine_Player_Event::Finished);
}

void PlayerClient::updatePowerups(float dt)
{
	// Activate stored powerup
	if (Controls::controlPressed(Controls::ControlFunction::ACTIVATE_POWER_UP) && m_powerupQueue.size() > 0 && isAlive())
	{
		PowerupType type = m_powerupQueue.front();
		m_powerupQueue.erase(m_powerupQueue.begin());

		m_powerups.push_back(createPowerupItem(type));
		m_powerups.back()->activate();
	}

	// Remove spent powerups
	for (std::vector<std::shared_ptr<PowerupItem>>::iterator it = m_powerups.begin(); it != m_powerups.end();)
	{
		if (it->get()->isFinished())
		{
			it = m_powerups.erase(it);
		}
		else
		{
			++it;
		}
	}
}

std::shared_ptr<PowerupItem> PlayerClient::createPowerupItem(PowerupType type)
{
	std::shared_ptr<PowerupItem> powerup;

	switch (type)
	{
	default:
	{
		std::string powerupTypeInt = std::to_string((int)type);
		ErrorLogger::logWarning("Unknown powerup type: " + powerupTypeInt + ", setting default powerup.");
	} // Intended fallthrough to create Nuke as deafult powerup. 
	case Nuke:
	{
		std::shared_ptr<NuclearBombThrower> nukeThrower = getScene()->createGameObject<NuclearBombThrower>();
		nukeThrower->init(m_playerId);
		powerup = nukeThrower;
	}
	break;

	case Drill:
	{
		std::shared_ptr<DrillRocketThrower> drillRocketThrower = getScene()->createGameObject<DrillRocketThrower>();
		drillRocketThrower->init(m_playerId);
		powerup = drillRocketThrower;
	}
	break;

	case Magnet:
	{
		std::shared_ptr<MineralMagnet> mineralMagnet = std::static_pointer_cast<MineralMagnet>(getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_MineralMagnet, getPosition()));
		mineralMagnet->init(m_playerId);
		powerup = mineralMagnet;
	}
	break;
	}

	return powerup;
}

void PlayerClient::updateToolBobbing(float dt)
{
	float walkingSpeed = min(float3(getPosition() - m_toolBobbingOldPos).Length() / max(float(dt), 0.0001f), 2.0f);
	m_toolBobbingOldPos = getPosition();

	if (isOnGroundContinuous(0.3f) && walkingSpeed > 0.f)
	{
		m_toolBobbingPosReturnAnimationValue = 0.f;
		m_toolBobbingPosAnimationValue += dt * m_toolBobbingPosAnimationSpeed * walkingSpeed;
		float3 offset = float3(cosf(m_toolBobbingPosAnimationValue + (float)M_PI * 0.5f), sinf(m_toolBobbingPosAnimationValue) * 0.1f, 0.f);
		offset.y -= abs(offset.x);
		offset *= 0.03f;

		// position offset
		m_toolBobbingPosOffset = float3::Transform(offset, getRotationMatrix());
		m_toolBobbingPosOffsetStartReturn = m_toolBobbingPosOffset;

		if (!m_walkingSound.isPlaying())
		{
			m_walkingSound.play();
		}
	}
	else
	{
		m_toolBobbingPosAnimationValue = 0.f;
		m_toolBobbingPosReturnAnimationValue += dt * 5.f;
		m_toolBobbingPosOffset = Lerp(m_toolBobbingPosOffsetStartReturn, float3(0.f), min(m_toolBobbingPosReturnAnimationValue, 1));

		m_walkingSound.stop();
	}
}

void PlayerClient::handleRegeneration()
{
	switch (m_regenerateState)
	{
	case RegenerateState::Begin: {
		m_regenerateState = RegenerateState::Active;
		m_regenHealthSound.fadeIn(1.0);
		m_regenHealthSound.play();
		break;
	}
	case RegenerateState::Active: {
		float percentage = getHealth() / getMaxHealth();
		HealingEvent event;
		event.healthPercentage = percentage;
		event.dispatch();

		m_regenHealthSound.setPitch(percentage);
		break;
	}
	case RegenerateState::End: {
		m_regenerateState = RegenerateState::Inactive;
		m_regenHealthSound.stop();
		break;
	}
	}
}

void PlayerClient::updateWeaponSwitching(float dt)
{
	if (IO::get()->getMouseMode() != DirectX::Mouse::MODE_RELATIVE) // in menu
		return;

	const ActiveWeaponTool preTool = m_activeWeaponTool;

	// Toggle button (Controller, Keyboard and Mouse)
	if (Controls::controlPressed(Controls::INTERACT))
		m_activeWeaponTool = xtd::incrementEnum(m_activeWeaponTool, 1); // cycle weapon
	
	// Scroll wheel
	if (IO::scrollWheelDelta() != 0 && m_scrollWeaponSwitchCooldown <= 0.0)
	{
		m_activeWeaponTool = xtd::incrementEnum(m_activeWeaponTool, 1); // cycle weapon
		m_scrollWeaponSwitchCooldown = 0.2;
	}
	else if (m_scrollWeaponSwitchCooldown > 0.0)
		m_scrollWeaponSwitchCooldown -= dt;

	// Keboard digits
	if (IO::keyPressed(DirectX::Keyboard::D1))
		m_activeWeaponTool = ActiveWeaponTool::MeleeTool;

	if (IO::keyPressed(DirectX::Keyboard::D2))
		m_activeWeaponTool = ActiveWeaponTool::ExplosiveTool;

	// Switching stuff
	if (preTool != m_activeWeaponTool) {
		m_toolSwappingSound.play();

		// send event when switched (used by UI)
		constexpr std::array toolMap = {
			WeaponSwitchEvent::ActiveTool::MeleeTool, // ActiveWeaponTool::MeleeTool
			WeaponSwitchEvent::ActiveTool::ExplosiveTool, // ActiveWeaponTool::ExplosiveTool
		};
		WeaponSwitchEvent ev;
		ev.activeTool = toolMap[(int)m_activeWeaponTool];
		ev.dispatch();
	}
}

bool PlayerClient::isWeaponActive(ActiveWeaponTool type) const
{
	return m_activeWeaponTool == type;
}

void PlayerClient::_update(float dt)
{
	if (m_godMode)
		return; // player is unused during god mode

	IO* io = IO::get();
	GP* gp = GP::getInstance();
	Camera& camera = Graphics::getInstance()->getCamera(m_linkedCameraIndex);

	if (Graphics::getInstance()->getActiveCameraIndex() == m_linkedCameraIndex || Graphics::getInstance()->getActiveCameraIndex() == CameraMode::thirdPerson)
	{
		//Emotes
		if (io->keyPressed(DirectX::Keyboard::Keys::D3))
			StateMachine::triggerEvent(StateMachine_Player_Event::OnEmote0);
		else if (io->keyPressed(DirectX::Keyboard::Keys::D4))
			StateMachine::triggerEvent(StateMachine_Player_Event::OnEmote1);
		else if (io->keyPressed(DirectX::Keyboard::Keys::D5))
			StateMachine::triggerEvent(StateMachine_Player_Event::OnEmote2);
		else if (io->keyPressed(DirectX::Keyboard::Keys::D6))
			StateMachine::triggerEvent(StateMachine_Player_Event::OnEmote3);
		else if (io->keyPressed(DirectX::Keyboard::Keys::D7))
			StateMachine::triggerEvent(StateMachine_Player_Event::OnEmote4);
		else if (io->keyPressed(DirectX::Keyboard::Keys::D8))
			StateMachine::triggerEvent(StateMachine_Player_Event::OnEmote5);

		float3 horizontalMovement = float3(0.0f);
		bool jump = false;

		// Only update input if mousemode is relative (i.e. not in pause menu)
		if (io->getMouseMode() == DirectX::Mouse::MODE_RELATIVE)
		{
			horizontalMovement = Controls::getHorizontalMovementInput();

			jump = Controls::controlDown(Controls::JUMP);

			if (jump)
				StateMachine::triggerEvent(StateMachine_Player_Event::OnJump);

			// Rotation (delta time should not be applied here)
			DirectX::XMINT2 mouseMovement = io->getMouseMovement();
			float3 rotation = VectorToEulerAngles(camera.getForward());

			if (!Controls::usingGamePad() && (mouseMovement.x != 0 || mouseMovement.y != 0))
			{
				rotation.y += (mouseMovement.x * m_rotationSpeed * io->getMouseSensitivity());
				rotation.x += (mouseMovement.y * m_rotationSpeed * io->getMouseSensitivity());
			}
			else if (gp->rightStickX() != 0.0f || gp->rightStickY() != 0.0f)
			{
				Controls::setUsingGamePad(true);
				float controllerRotationSpeed = float(dt) * 6.0f * gp->getControllerSensitivity();
				rotation.y += (gp->rightStickX() * abs(gp->rightStickX()) * controllerRotationSpeed);
				rotation.x += (gp->rightStickY() * abs(gp->rightStickY()) * -controllerRotationSpeed);
			}

			const bool isThirdPerson = Graphics::getInstance()->getActiveCameraIndex() == CameraMode::thirdPerson;
			const float downAngle = isThirdPerson ? 0.9f : 0.999f;  // quick fix for third person camera turning to the side when looking up or down.

			rotation.x = Clamp(rotation.x, downAngle * -DirectX::XM_PI / 2, downAngle * DirectX::XM_PI / 2);

			setYawPitchRoll(rotation.y, rotation.x, rotation.z);
			camera.setYawPitchRoll(rotation.y, rotation.x, rotation.z);

		}
		// tool bobbing
		if (jump)
			m_timeNotOnGround = 990.f; // definetly not onground false negative
		updateToolBobbing(dt);

		if (isJumping())
		{
			m_jumpSound.play();
		}

		float3 forward = camera.getForward();
		forward.y = 0;
		forward.Normalize();
		float3 right = camera.getRight();

		if (isOnGround())
		{
			// horizontal movement
			CharacterController::addForce(forward * horizontalMovement.z * m_movementSpeed +
				right * horizontalMovement.x * m_movementSpeed);

			// jumping
			if (jump)
			{
				float3 velocity = getVelocity();
				velocity.y = m_jumpForce;
				setVelocity(velocity);
				m_jumpedDuringFrame = true;
			}
			else {
				m_jumpedDuringFrame = false;
			}

			m_jumpTimer = m_jumpMaxTime; // reset jump timer
		}
		else
		{
			// in air
			// horizontal movement
			float3 desiredVelocity = forward * horizontalMovement.z + right * horizontalMovement.x;
			float3 desiredDirection = desiredVelocity;
			desiredVelocity *= m_desiredSpeedInAir;


			if (desiredVelocity.Length() > 0)
			{
				float speedInDir = getVelocity().Dot(desiredDirection);
				float3 flatVelocity = getVelocity() - speedInDir * desiredDirection;
				if (speedInDir < m_desiredSpeedInAir)
				{
					float speedDiff = m_desiredSpeedInAir - speedInDir;
					float newSpeed = speedInDir + speedDiff * (1 - (float)pow(m_inAirAcceleration, dt));
					setVelocity(flatVelocity + newSpeed * desiredDirection);
				}
			}

			// jumping
			if (m_jumpTimer > 0 && jump)
			{
				m_jumpTimer = 0; // nullify jump timer after jump
				float3 velocity = getVelocity();
				velocity.y = m_jumpForce; // set jump force
				setVelocity(velocity);
				m_jumpedDuringFrame = true;
			}
			else {
				m_jumpedDuringFrame = false;
			}
			m_jumpTimer = Clamp<float>(m_jumpTimer - dt, 0, 1); // reduce jump timer when in air
			if (m_pickaxeTimer > 0.1 && !isOnGroundContinuous(0.3f))
				StateMachine::triggerEvent(StateMachine_Player_Event::OnFalling);

			{ // apply gravity
				float gravity = 9.82f;
				float3 velocity = getVelocity();
				velocity.y -= gravity * dt;
				setVelocity(velocity);
			}

		}

		m_landingTimer += dt;
		m_pickaxeTimer += dt;
		if (/*!m_pickaxe.isAnimationPlaying()*/ m_pickaxeTimer > 0.1 && isAlive())
		{
			float3 velocity = getVelocity();
			if (isOnGroundContinuous()) {
				bool anyMovement = (abs(velocity.x) >= 0.05 || abs(velocity.z) >= 0.05);
				StateMachine::triggerEvent(anyMovement ? StateMachine_Player_Event::AnyMovement : StateMachine_Player_Event::NoMovement);
			}
		}

		// apply velocity to movement
		if (isAlive()) {
			physx::PxFilterData queryFilterData(FilterGroups::GROUP0 | FilterGroups::GROUP2, 0, 0, 0);
			physx::PxControllerFilters filters(&queryFilterData);
			move(getVelocity() * dt, dt, filters);
		}

		camera.setPosition(getPosition() + float3(0, 0.1f, 0));
		m_timeNotOnGround += dt;
		if (isOnGround())
		{
			setVelocity(float3::Zero); // reset velocity
			m_timeNotOnGround = 0;
		}

		// update powerups
		updatePowerups(dt);

		// update weapon switching
		updateWeaponSwitching(dt);

		// set equipped tools
		if (m_explosionTool)
			m_explosionTool->setEquipped(isAlive() && isWeaponActive(ActiveWeaponTool::ExplosiveTool));
		if (m_movementTool)
			m_movementTool->setEquipped(isAlive()); // always equipped when alive
		if (m_meleeTool)
			m_meleeTool->setEquipped(isAlive() && isWeaponActive(ActiveWeaponTool::MeleeTool));

		float3 desiredToolTarget = camera.getPosition() + camera.getForward() * 2.f;
		if (Graphics::getInstance()->getActiveCameraIndex() == CameraMode::thirdPerson) {
			Camera& thirdPersonCam = Graphics::getInstance()->getCamera(2);
			const float3 headPos = camera.getPosition();
			const float3 thirdPersPos = thirdPersonCam.getPosition();
			const float3 thirdPersNormal = thirdPersonCam.getForward();
			const float3 rayPos = thirdPersonCam.getPosition() + (headPos - thirdPersPos).Dot(thirdPersNormal) * thirdPersNormal;
			const float3 rayDir = thirdPersonCam.getForward();
			float rayDist = 1000.f;
			float3 interPos, interNormal;
			if (getScene()->raycast(rayPos, rayDir, rayDist, interPos, interNormal)) {
				desiredToolTarget = interPos;
			}
		}

		// Update Explosion Tool
		if (m_explosionTool.get()) {
			//float3 bobbingOffset;
			//if (!m_explosionTool->isActive()) {
			//	bobbingOffset = m_toolBobbingPosOffset; // apply bobbing if idle
			//}
			m_explosionTool->setPosition(camera.getPosition());
			//m_explosionTool->setRotation(camera.getRotation());
			m_explosionTool->lookAt(desiredToolTarget);
			m_explosionTool->update(dt);
		}
		// Update Movement Tool
		if (m_movementTool.get()) {
			m_movementTool->setPosition(camera.getPosition() + m_toolBobbingPosOffset);
			//m_movementTool->setRotation(camera.getRotation());
			m_movementTool->lookAt(desiredToolTarget);
			m_movementTool->update(dt);

			// Handle animation for grapple
			if (m_movementTool->isMovementActive() && m_movementTool->getToolType() == MovementToolType::Grapple) {
				if (m_pickaxeTimer > 0.1)
				{
					StateMachine::triggerEvent(StateMachine_Player_Event::OnGrapple);
				}
			}
			else
				StateMachine::triggerEvent(StateMachine_Player_Event::OnGrappleRelease);
		}
		// Update Melee Tool
		if (m_meleeTool.get()) {
			float3 bobbingOffset;
			if (!m_meleeTool->isActive()) {
				bobbingOffset = m_toolBobbingPosOffset; // apply bobbing if idle
			}
			m_meleeTool->setPosition(camera.getPosition() + bobbingOffset);
			//m_meleeTool->setRotation(camera.getRotation());
			m_meleeTool->lookAt(desiredToolTarget);
			m_meleeTool->update(dt);
		}
	}

	sendMineralsToHUD();

	{ // update headlamp
		m_headlamp.setPosition(camera.getPosition());
		m_headlamp.setDirection(camera.getForward());
		float interpolationSign = (getScene()->m_mc->isScannerActive() ? -1.f : 1.f);
		m_headlampFadeTimer = Clamp<float>(m_headlampFadeTimer + dt * interpolationSign, 0.f, m_headlampFadeDuration);
		m_headlamp.setIntensity(m_headlampIntensity * (m_headlampFadeTimer / m_headlampFadeDuration));
	}

	if (m_onGround && m_landed)
	{
		gp->startLandingVibration();
		m_landed = false;
	}

	// update mineral depositing effect
	m_depositEffect.setPosition(getPosition() + float3(0, 0.25f, 0));
	m_depositEffect.update(dt);

	// Sync to enemy
	if (m_playerState) {
		UpdateEnemyData data;
		data.position = getPosition() + float3(0.f, -0.15f - 0.1f, 0.f);
		data.rotation = isAlive() ? getRotation() : m_animated_character.getRotation(); // don't sync rotating dead body.
		data.direction = float3(0, 0, 1);
		data.animation = m_syncAnimation;
		data.activeTool = m_activeWeaponTool;

		// TODO: can sync grapple here?
		//       data.grappleData
		m_playerState->updateEnemy(data);
	}

	handleRegeneration();

	// State Machine
	updateAnimationStateMachine(dt);

	{
		Camera& thirdPersonCam = Graphics::getInstance()->getCamera(2);

		const float3 aliveThirdPersonCamOffset(0.25f, 0.2f, -0.8f);
		const float3 deadThirdPersonCamOffset(0.0f, 0.0f, -1.5f);
		const float cameraSpeed = 5.0f;

		float3 maxThirdPersonCamOffset = aliveThirdPersonCamOffset;
		float thirdPersonCamLookAtDist = 10.f;
		float intersectionOffset = 0.1f;

		static float3 currentThirdPersonCamOffset = maxThirdPersonCamOffset;

		if (!isAlive())
		{
			maxThirdPersonCamOffset = deadThirdPersonCamOffset;
		}

		float3 desiredThirdPersonCamPos = float3::Transform(maxThirdPersonCamOffset, camera.getViewMatrix().Invert());

		float3 rayDir = (desiredThirdPersonCamPos - camera.getPosition());
		float rayDist = rayDir.Length();
		rayDir /= rayDist;
		float3 intersectionPos, intersectionNormal;
		if (getScene()->raycast(camera.getPosition(), Normalize(desiredThirdPersonCamPos - camera.getPosition()), rayDist, intersectionPos, intersectionNormal)) {
			desiredThirdPersonCamPos = intersectionPos - rayDir * intersectionOffset;
		}

		desiredThirdPersonCamPos = float3::Transform(desiredThirdPersonCamPos, camera.getViewMatrix());

		currentThirdPersonCamOffset += (desiredThirdPersonCamPos - currentThirdPersonCamOffset) * cameraSpeed * dt;
		if (currentThirdPersonCamOffset.Length() > desiredThirdPersonCamPos.Length())
			currentThirdPersonCamOffset = desiredThirdPersonCamPos;

		float3 worldThirdPersonCamPos = float3::Transform(currentThirdPersonCamOffset, camera.getViewMatrix().Invert());

		thirdPersonCam.setPosition(worldThirdPersonCamPos);
		thirdPersonCam.lookAt(camera.getPosition() + camera.getForward() * thirdPersonCamLookAtDist);

#if DEV_MODE
		if (IO::keyPressed(DirectX::Keyboard::K)) {
			Graphics::getInstance()->setActiveCameraIndex(Graphics::getInstance()->getActiveCameraIndex() == CameraMode::firstPerson ? CameraMode::thirdPerson : CameraMode::firstPerson);
		}
#endif

		if (Graphics::getInstance()->getActiveCameraIndex() == CameraMode::thirdPerson)
			updateVisibility(rayDist);

		m_animated_character.setPosition(getPosition() + float3(0.f, -0.15f - 0.1f, 0.f));
		if (isAlive())
		{
			const float3 camEuler = VectorToEulerAngles(camera.getForward());
			m_animated_character.setYawPitchRoll(camEuler.y, 0.f, camEuler.z);
		}
		m_animated_character.update(dt);
		m_animated_character.setLooping(false);
	}
}

std::string PlayerClient::getName()
{
	return m_name;
}

ClientID PlayerClient::getId()
{
	return m_playerId;
}

bool PlayerClient::isOnGround()
{
	return m_onGround;
}

bool PlayerClient::isOnGroundContinuous(float time)
{
	return m_timeNotOnGround < time;
}

float3 PlayerClient::getCenterPosition() const
{
	return getPosition() + float3(0, 0.33f / 2, 0);
}

void PlayerClient::setGodMode(bool state)
{
	m_godMode = state;
	Graphics::getInstance()->setActiveCameraIndex(state ? 0 : 2);
	if (state) { // larry and bot shall not target player if in god mode
		Taggable::attachTag(Taggable::Tag_ExcludeAsTargetForLarry);
		Taggable::attachTag(Taggable::Tag_ExcludeAsTargetForBot);
	}
	else {
		Taggable::removeTag(Taggable::Tag_ExcludeAsTargetForLarry);
		Taggable::removeTag(Taggable::Tag_ExcludeAsTargetForBot);
	}
}

bool PlayerClient::getGodMode() const
{
	return m_godMode;
}

void PlayerClient::setName(std::string name)
{
	m_name = name;
}

void PlayerClient::setId()
{
	m_playerId = Network::getInstance()->getClientId();
}

void PlayerClient::move(float3 dir, float dt, physx::PxControllerFilters filter)
{
	physx::PxVec3 disp(dir.x, dir.y, dir.z);

	m_collisionsOnMove = false; // reset
	const physx::PxU32 flags = m_characterController->move(disp, 0.0001f, dt, filter);	// filter properties is right now set to NULL. elapsedTime doesn't seem to do anything

	// Check landing
	bool flatGround = m_latestCollisionNormal.Dot(float3(0, 1, 0)) > m_slopeLimit; // is on flat ground
	bool hasControlOfMovement = ((m_movementTool.get() == nullptr || !m_movementTool->isMovementActive()) && m_knockbackFrictionTimer <= 0.0f); // player will slide if movement tool is active
	bool collidedWithGround = (flags & physx::PxControllerCollisionFlag::eCOLLISION_DOWN || flags & physx::PxControllerCollisionFlag::eCOLLISION_SIDES);

	if (collidedWithGround && flatGround && hasControlOfMovement)
	{
		StateMachine::triggerEvent(StateMachine_Player_Event::OnLanding); // spam event every frame to ensure animation dont get stuck in falling animation
		if (m_airTime > m_airTimeLimit)
		{
			float3 impactVelocity = getVelocity();

			m_landingTimer = 0.f;
			m_landed = true;

			if (impactVelocity.Length() >= m_highImpactVelocityLimit)
			{
				m_landedHighSound.play();
			}
			else
			{
				m_landedSound.play();
			}
		}

		m_airTime = 0.0f;
		m_onGround = true;
	}
	else
	{
		m_airTime += dt;
		m_onGround = false;
	}

	if (m_knockbackFrictionTimer > 0.0f)
		m_knockbackFrictionTimer -= dt;

	physx::PxExtendedVec3 newPosition = m_characterController->getPosition();
	GameObject::setPosition(float3((float)newPosition.x, (float)newPosition.y, (float)newPosition.z));
}

void PlayerClient::setPosition(float3 position)
{
	GameObject::setPosition(position);
	m_characterController->setPosition(physx::PxExtendedVec3(position.x, position.y, position.z));
}

void PlayerClient::onShapeHit(const physx::PxControllerShapeHit& hit)
{
	// remove velocity force against normal
	float3 normal = float3(hit.worldNormal.x, hit.worldNormal.y, hit.worldNormal.z);
	CharacterController::addForce(-normal * getVelocity().Dot(normal));

	// store information on collision
	m_collisionsOnMove = true; // collided in move
	m_latestCollisionNormal = normal;
}

void PlayerClient::onControllerHit(const physx::PxControllersHit& hit)
{
}

void PlayerClient::onObstacleHit(const physx::PxControllerObstacleHit& hit)
{
}

physx::PxControllerBehaviorFlags PlayerClient::getBehaviorFlags(const physx::PxShape& shape, const physx::PxActor& actor)
{
	return physx::PxControllerBehaviorFlags();
}

physx::PxControllerBehaviorFlags PlayerClient::getBehaviorFlags(const physx::PxController& controller)
{
	return physx::PxControllerBehaviorFlags();
}

physx::PxControllerBehaviorFlags PlayerClient::getBehaviorFlags(const physx::PxObstacle& obstacle)
{
	return physx::PxControllerBehaviorFlags();
}

void PlayerClient::updateVisibility(float distanceToCamera)
{
	constexpr float maxFactor = 0.7f;
	constexpr float minFactor = 0.2f;

	const float visibility = Map(distanceToCamera, minFactor, maxFactor, 0.f, 1.f);
	m_animated_character.setColorAlpha(visibility);

	//if (m_explosionTool)
	//	m_explosionTool->setColorAlpha(visibility); // maybe todo
	if (m_movementTool)
		m_movementTool->setColorAlpha(visibility);
	//if (m_meleeTool)
	//	m_meleeTool->setColorAlpha(visibility); // // maybe todo
}

void PlayerClient::setupAnimationStateMachine()
{
	std::array<StateMachine_PlayerAnimationData, StateMachine_Player_ModeId::LENGTH> modesData;
	modesData[StateMachine_Player_ModeId::Idle] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Idle, 1.f);
	modesData[StateMachine_Player_ModeId::Run] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Sprint, 1.f);
	modesData[StateMachine_Player_ModeId::JumpStart] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::JumpStart, 1.f);
	modesData[StateMachine_Player_ModeId::Fall] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Falling, 1.f);
	modesData[StateMachine_Player_ModeId::Land] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Landing, 1.f);
	modesData[StateMachine_Player_ModeId::Die] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Die, 0.8f);
	modesData[StateMachine_Player_ModeId::TakeDamage] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::TakeDamage, 1.f);
	modesData[StateMachine_Player_ModeId::Grapple] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Grapple, 1.f);
	modesData[StateMachine_Player_ModeId::Emote0] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Dance, 1.f);
	modesData[StateMachine_Player_ModeId::Emote1] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Pose, 1.f);
	modesData[StateMachine_Player_ModeId::Emote2] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::IdleNoseScratch, 1.f);
	modesData[StateMachine_Player_ModeId::Emote3] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Yes, 1.f);
	modesData[StateMachine_Player_ModeId::Emote4] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::No, 1.f);
	modesData[StateMachine_Player_ModeId::Emote5] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::Wave, 1.f);
	modesData[StateMachine_Player_ModeId::Emote6] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::OTPose, 1.f); // unused
	modesData[StateMachine_Player_ModeId::Emote7] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::OTPose, 1.f); // unused
	modesData[StateMachine_Player_ModeId::Emote8] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::OTPose, 1.f); // unused
	modesData[StateMachine_Player_ModeId::Emote9] = StateMachine_PlayerAnimationData(NetShared::AnimationEvent::AnimationType::OTPose, 1.f); // unused
	for (const auto& data : modesData)
		StateMachine::addMode(data);

	StateMachineGroup group_movement = StateMachineGroup() + StateMachine_Player_ModeId::Idle + StateMachine_Player_ModeId::Run;
	StateMachineGroup group_all;
	for (size_t i = 0; i < StateMachine_Player_ModeId::LENGTH; i++)
		group_all += i;
	StateMachineGroup group_emotes;
	for (size_t i = StateMachine_Player_ModeId::Emote0; i <= StateMachine_Player_ModeId::Emote9; i++)
		group_emotes += i;

	// Movement
	StateMachine::addTransition(StateMachine_Player_ModeId::Idle, StateMachine_Player_ModeId::Run, StateMachine_Player_Event::AnyMovement);
	StateMachine::addTransition(StateMachine_Player_ModeId::Run, StateMachine_Player_ModeId::Idle, StateMachine_Player_Event::NoMovement);
	StateMachine::addTransition(StateMachine_Player_ModeId::Idle, StateMachine_Player_ModeId::Idle, StateMachine_Player_Event::Finished); // Idle Looping
	StateMachine::addTransition(StateMachine_Player_ModeId::Run, StateMachine_Player_ModeId::Run, StateMachine_Player_Event::Finished); // Run Looping
	// Movement -> Jumping
	StateMachine::addTransition(group_movement, StateMachine_Player_ModeId::JumpStart, StateMachine_Player_Event::OnJump);
	StateMachine::addTransition(group_movement, StateMachine_Player_ModeId::Fall, StateMachine_Player_Event::OnFalling);
	// Jumping transitions
	StateMachine::addTransition(StateMachine_Player_ModeId::JumpStart, StateMachine_Player_ModeId::Fall, StateMachine_Player_Event::Finished);
	StateMachine::addTransition(StateMachine_Player_ModeId::Fall, StateMachine_Player_ModeId::Land, StateMachine_Player_Event::OnLanding);
	StateMachine::addTransition(StateMachine_Player_ModeId::JumpStart, StateMachine_Player_ModeId::Land, StateMachine_Player_Event::OnLanding);
	StateMachine::addTransition(StateMachine_Player_ModeId::Land, StateMachine_Player_ModeId::Idle, StateMachine_Player_Event::Finished);
	StateMachine::addTransition(StateMachine_Player_ModeId::Fall, StateMachine_Player_ModeId::Fall, StateMachine_Player_Event::Finished); // Fall Looping
	// Death
	StateMachine::addTransition(group_all, StateMachine_Player_ModeId::Die, StateMachine_Player_Event::OnDeath);
	StateMachine::addTransition(StateMachine_Player_ModeId::Die, StateMachine_Player_ModeId::Idle, StateMachine_Player_Event::OnRespawn);
	// Take Damage
	StateMachine::addTransition(group_all - StateMachine_Player_ModeId::Die, StateMachine_Player_ModeId::TakeDamage, StateMachine_Player_Event::OnDamage);
	StateMachine::addTransition(StateMachine_Player_ModeId::TakeDamage, StateMachine_Player_ModeId::Idle, StateMachine_Player_Event::Finished);
	// Grapple
	StateMachine::addTransition(group_all - StateMachine_Player_ModeId::Die - StateMachine_Player_ModeId::TakeDamage - StateMachine_Player_ModeId::Grapple, StateMachine_Player_ModeId::Grapple, StateMachine_Player_Event::OnGrapple);
	StateMachine::addTransition(StateMachine_Player_ModeId::Grapple, StateMachine_Player_ModeId::Idle, StateMachine_Player_Event::OnGrappleRelease); // Grapple Looping
	StateMachine::addTransition(StateMachine_Player_ModeId::Grapple, StateMachine_Player_ModeId::Grapple, StateMachine_Player_Event::Finished); // Grapple Looping
	// Emote
	std::array<bool, StateMachine_Player_ModeId::LENGTH> emoteIsLooping;
	emoteIsLooping[StateMachine_Player_ModeId::Emote0] = true; // Dance emote shall loop
	for (size_t i = StateMachine_Player_ModeId::Emote0; i <= StateMachine_Player_ModeId::Emote9; i++) {
		UINT64 emoteIdx = i - StateMachine_Player_ModeId::Emote0;
		StateMachine_Player_Event::Enum onEmoteI = StateMachine_Player_Event::Enum(StateMachine_Player_Event::OnEmote0 + emoteIdx);
		StateMachine_Player_ModeId::Enum modeEmoteI = StateMachine_Player_ModeId::Enum(i);
		StateMachine::addTransition(group_emotes + StateMachine_Player_ModeId::Idle, modeEmoteI, onEmoteI);
		if (emoteIsLooping[i]) {
			StateMachine::addTransition(modeEmoteI, modeEmoteI, StateMachine_Player_Event::Finished); // Emote looping
		}
		else {
			StateMachine::addTransition(modeEmoteI, StateMachine_Player_ModeId::Idle, StateMachine_Player_Event::Finished);
		}
	}
	StateMachine::addTransition(group_emotes, StateMachine_Player_ModeId::Run, StateMachine_Player_Event::AnyMovement);
	StateMachine::addTransition(group_emotes, StateMachine_Player_ModeId::JumpStart, StateMachine_Player_Event::OnJump);
	StateMachine::addTransition(group_emotes, StateMachine_Player_ModeId::Fall, StateMachine_Player_Event::OnFalling);

}

void PlayerClient::updateAnimationStateMachine(float dt)
{
	if (bool noChange = m_stateMachine_isOngoing == m_animated_character.isOngoing(); noChange)
		return;

	m_stateMachine_isOngoing = m_animated_character.isOngoing();
	if (!m_stateMachine_isOngoing) {
		StateMachine::triggerEvent(StateMachine_Player_Event::Finished);
	}
}

void PlayerClient::onStateMachineTransition(StateMachineModeId from, StateMachineModeId to, StateMachineEvent event)
{
	const StateMachine_PlayerAnimationData& nextMode = StateMachine::getModeData(to);
	// Set animation
	m_animated_character.setNextAnimation(nextMode.m_animationType, nextMode.m_animationSpeed);
	// Sync animation
	NetShared::AnimationEvent animation;
	animation.playerId = Network::getInstance()->getClientId();
	animation.type = nextMode.m_animationType;
	animation.animationSpeed = nextMode.m_animationSpeed;
	m_syncAnimation = animation;
}

DirectX::BoundingBox PlayerClient::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

bool PlayerClient::isJumping() const
{
	return m_jumpedDuringFrame;
}

bool PlayerClient::havePowerupCapacity()
{
	return m_powerupQueue.size() < m_powerupCapacity;
}

bool PlayerClient::pickupPowerup(PowerupType type)
{
	bool m_pickedUpPowerup = false;

	if (havePowerupCapacity())
	{
		m_powerupQueue.push_back(type);
		m_pickedUpPowerup = true;
	}

	return m_pickedUpPowerup;
}

void PlayerClient::onHealthChanged(float previousHealth)
{
	const float healthChanged = getHealth() - previousHealth;
	sendHealthFeedback(healthChanged);
}

void PlayerClient::onBagChanged(int previousBag)
{
	// send score event
	DropAmountEvent event;
	event.minerals = getBagScore() - previousBag;
	event.dispatch();

	sendMineralsToHUD();
}

void PlayerClient::onBankChanged(int previousBank)
{
	sendMineralsToHUD();
}

void PlayerClient::onDeath()
{
	dropMinerals();
	StateMachine::triggerEvent(StateMachine_Player_Event::OnDeath);
	// Handle Explosion Tool on Death
	if (m_explosionTool.get())
		m_explosionTool->reset(); // reset on death
	if (m_movementTool.get())
		m_movementTool->reset(); // reset on death
	if (m_meleeTool.get())
		m_meleeTool->reset(); // reset on death
	m_knockbackFrictionTimer = 0.0f;

	// Remove all active powerups on death
	for (unsigned int i = 0; i < m_powerups.size(); i++)
	{
		m_powerups[i]->stop();
	}

	PlayerDeadEvent event;
	event.dead = true;
	event.timer = 5.f; // hardcoded value (PlayerState responsible for respawning)
	event.inventoryScore = getBagScore();
	event.dispatch();
}

void PlayerClient::onRespawn(float3 position)
{
	setPosition(position);

	PlayerDeadEvent event;
	event.dead = false;
	event.timer = 0;
	event.dispatch();

	StateMachine::triggerEvent(StateMachine_Player_Event::OnRespawn);
}

void PlayerClient::onRegenerate(bool isStarting)
{
	m_regenerateState = (isStarting ? RegenerateState::Begin : RegenerateState::End);
}

void PlayerClient::onKnockback(float3 knockback)
{
	CharacterController::addForce(knockback);
	m_knockbackFrictionTimer = m_knockbackNoFrictionTime;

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

void PlayerClient::dropMinerals()
{
	for (size_t i = 0; i < 5; i++)
	{
		// spawn mineral shard
		Transformation shardTransform;
		shardTransform.setPosition(getPosition() + getForward() * 0.01f);
		shardTransform.lookTo(float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1)));
		shardTransform.setScale(float3(1.f) * 1.5f);
		std::shared_ptr<GameObject> object = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_Shard, shardTransform.getPosition(), shardTransform.getRotation(), shardTransform.getScale());
		MineralShard* shardPtr = static_cast<MineralShard*>(object.get());
		std::string particleMeshName = Mineral::s_mineralParticles[rand() % Mineral::s_mineralParticles.size()];
		float3 color = Mineral::s_mineralColors[rand() % Mineral::s_mineralColors.size()];
		shardPtr->init(particleMeshName, color);
		float3 force = float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1));
		force.Normalize();
		force *= 2.f;
		shardPtr->addForce(force);
	}
}
