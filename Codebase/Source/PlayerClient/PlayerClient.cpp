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

	m_headlamp.setLightCookie(m_headlampLightCookie);

	m_takeDamageSound.setSound("playerTakeDamage");
	m_jumpSound.setSound("jump");
	m_landedSound.setSound("landed");
	m_landedHighSound.setSound("landedHigh");
	m_walkingSound.setSound("walkingDirt");
	m_toolSwappingSound.setSound("toolSwap");
	m_regenHealthSound.setSound("regenHum");
	m_regenHealthSound.setEffects(false);

	attach<Event_PowerupEffect>();
	attach<PlayerNearDepositStationEvent>();
	attach<KnockBackEvent>();
}

PlayerClient::~PlayerClient()
{
}

void PlayerClient::_draw(const float4x4& matrix)
{
	if (isAlive())
	{
		//m_pickaxe.draw();
		m_headlamp.draw();
		if (m_explosionTool && isWeaponActive(ActiveWeaponTool::ExplosiveTool))
			m_explosionTool->draw();
		if (m_movementTool)
			m_movementTool->draw();
		if (m_meleeTool && isWeaponActive(ActiveWeaponTool::MeleeTool))
			m_meleeTool->draw();
	}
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
	if (Event_PowerupEffect::getEventID() == id)
	{
		const Event_PowerupEffect* data = static_cast<const Event_PowerupEffect*>(e);
		bool isLocalClient = (data->clientId == Network::getInstance()->getClientId());
		if (isLocalClient) {
			// Handle powerup effect
			PowerupType type = (PowerupType)data->type;
			bool isActivated = data->isActivated;
			m_powerupStates[data->type] = isActivated;
			switch (type)
			{
			case Nuke:
				if (isActivated) {
					float3 nukePos = getPosition() + getUp() * -0.12f;
					std::shared_ptr<GameObject> nukePtr = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_Nuke, nukePos);
					NuclearBomb* heldDynamitePtr = static_cast<NuclearBomb*>(nukePtr.get());
					heldDynamitePtr->init(m_playerId);

					heldDynamitePtr->setRotation(getRotation());
					heldDynamitePtr->setPosition(nukePos);
					heldDynamitePtr->setColor(getPlayerState()->getData().teamColor);

					float3 throwVec = getForward() + float3(0.0f, 0.4f, 0.0f);
					throwVec.Normalize();

					heldDynamitePtr->physicsActive(true);
					heldDynamitePtr->setHeld(false);
					heldDynamitePtr->addForce(throwVec * 500.0f);
					heldDynamitePtr->ignite();
				}
				else {

				}
				break;
			case Laser:
				if (isActivated) {
					m_laserCannon->activate();
				}
				else {
					m_laserCannon->deactivate();
				}
				break;
			case Magnet:
				if (isActivated) {
					m_mineralMagnet->activate();
				}
				else {
					m_mineralMagnet->deactivate();
				}
			}
		}
	}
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
	LobbyManager::LobbyPlayerInfo* playerInfo = Network::getInstance()->getLobbyManager().getLobbyPlayer(Network::getInstance()->getSteamId());
	if (playerInfo == nullptr) {
		LOG_ERROR("PlayerClient didnt find lobby player info.");
	}
	else {
		PlayerState::PlayerData data;
		data.clientId = Network::getInstance()->getClientId();
		data.steamId = playerInfo->m_steamId;
		data.name = playerInfo->m_name;
		data.teamIndex = playerInfo->m_teamIndex;
		data.teamColor = playerInfo->m_teamColor;
		data.maxHealth = 100.f;
		data.health = 100.f;
		data.scoreBank = 0;
		data.scoreBag = 0;

		std::shared_ptr<GameObject> playerState = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_PlayerState);
		m_playerState = static_cast<PlayerState*>(playerState.get());
		m_playerState->initialize(data, this);
		I_PlayerForwarder::setPlayerInterface(m_playerState);
	}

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

	m_laserCannon = static_cast<LaserCannon*>(getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_Laser, getPosition()).get());
	m_laserCannon->init(m_playerId);
	m_mineralMagnet = static_cast<MineralMagnet*>(getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_MineralMagnet, getPosition()).get());
	m_mineralMagnet->init(m_playerId);

}

void PlayerClient::updateToolBobbing(double dt)
{
	float walkingSpeed = min(float3(getPosition() - m_toolBobbingOldPos).Length() / max(float(dt), 0.0001f), 2.0f);
	m_toolBobbingOldPos = getPosition();

	if (isOnGroundContinuous(0.3f) && walkingSpeed > 0.f)
	{
		m_toolBobbingPosReturnAnimationValue = 0.f;
		m_toolBobbingPosAnimationValue += (float)dt * m_toolBobbingPosAnimationSpeed * walkingSpeed;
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
		m_toolBobbingPosReturnAnimationValue += (float)dt * 5.f;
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

void PlayerClient::updateWeaponSwitching(double dt)
{
	if (IO::get()->getMouseMode() != DirectX::Mouse::MODE_RELATIVE) // in menu
		return;

	if (Controls::controlPressed(Controls::INTERACT) || IO::scrollWheelDelta() != 0) {
		m_toolSwappingSound.play();
		m_activeWeaponTool = (ActiveWeaponTool)((int(m_activeWeaponTool) + 1) % int(ActiveWeaponTool::LENGTH)); // cycle weapon
	}
	if (IO::keyPressed(DirectX::Keyboard::D1))
	{
		if (m_activeWeaponTool != ActiveWeaponTool::MeleeTool)
			m_toolSwappingSound.play();
		m_activeWeaponTool = ActiveWeaponTool::MeleeTool;
	}
	if (IO::keyPressed(DirectX::Keyboard::D2))
	{
		if (m_activeWeaponTool != ActiveWeaponTool::ExplosiveTool)
			m_toolSwappingSound.play();
		m_activeWeaponTool = ActiveWeaponTool::ExplosiveTool;
	}
}

bool PlayerClient::isWeaponActive(ActiveWeaponTool type) const
{
	return m_activeWeaponTool == type;
}

void PlayerClient::_update(double dt)
{
	if (m_godMode)
		return; // player is unused during god mode

	if (m_currentAnimation != m_syncAnimation.type)
	{
		m_currentAnimation = m_syncAnimation.type;
	}
	IO* io = IO::get();
	GP* gp = GP::getInstance();
	Camera& camera = Graphics::getInstance()->getCamera(m_linkedCameraIndex);

	if (Graphics::getInstance()->getActiveCameraIndex() == m_linkedCameraIndex)
	{
		//Emotes
		if (io->keyPressed(DirectX::Keyboard::Keys::D1))
		{
			changeAnimation(NetShared::AnimationEvent::AnimationType::Dance);

		}
		else if (io->keyPressed(DirectX::Keyboard::Keys::D2))
		{
			changeAnimation(NetShared::AnimationEvent::AnimationType::Pose);
		}
		else if (io->keyPressed(DirectX::Keyboard::Keys::D3))
		{
			changeAnimation(NetShared::AnimationEvent::AnimationType::IdleNoseScratch);
		}
		else if (io->keyPressed(DirectX::Keyboard::Keys::D4))
		{
			changeAnimation(NetShared::AnimationEvent::AnimationType::Yes);
		}
		else if (io->keyPressed(DirectX::Keyboard::Keys::D5))
		{
			changeAnimation(NetShared::AnimationEvent::AnimationType::No);
		}
		else if (io->keyPressed(DirectX::Keyboard::Keys::D6))
		{
			changeAnimation(NetShared::AnimationEvent::AnimationType::Wave);
		}

		float3 horizontalMovement = float3(0.0f);
		bool jump = false;

		// Only update input if mousemode is relative (i.e. not in pause menu)
		if (io->getMouseMode() == DirectX::Mouse::MODE_RELATIVE)
		{
			horizontalMovement = Controls::getHorizontalMovementInput();

			jump = Controls::controlDown(Controls::JUMP);

			if (jump)
				changeAnimation(NetShared::AnimationEvent::AnimationType::JumpStart);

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

			rotation.x = Clamp(rotation.x, 0.999f * -DirectX::XM_PI / 2, 0.999f * DirectX::XM_PI / 2);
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
			m_jumpTimer = Clamp<float>(m_jumpTimer - (float)dt, 0, 1); // reduce jump timer when in air
			if (m_pickaxeTimer > 0.1 && !isOnGroundContinuous(0.3f) && m_currentAnimation != NetShared::AnimationEvent::AnimationType::Landing && m_currentAnimation != NetShared::AnimationEvent::AnimationType::JumpStart
				&& m_currentAnimation != NetShared::AnimationEvent::AnimationType::Falling
				&& m_currentAnimation != NetShared::AnimationEvent::AnimationType::Die)
				changeAnimation(NetShared::AnimationEvent::AnimationType::Falling, 1.0f);

			{ // apply gravity
				float gravity = 9.82f;
				float3 velocity = getVelocity();
				velocity.y -= gravity * (float)dt;
				setVelocity(velocity);
			}

		}

		m_landingTimer += (float)dt;
		m_pickaxeTimer += (float)dt;
		if (/*!m_pickaxe.isAnimationPlaying()*/ m_pickaxeTimer > 0.1 && isAlive())
		{
			float3 velocity = getVelocity();
			if ((abs(velocity.x) >= 0.05 || abs(velocity.z) >= 0.05) && isOnGroundContinuous())
			{
				changeAnimation(NetShared::AnimationEvent::AnimationType::Sprint, velocity.Length());
			}
			else if (isOnGroundContinuous() && m_currentAnimation != NetShared::AnimationEvent::AnimationType::Dance
				&& m_currentAnimation != NetShared::AnimationEvent::AnimationType::Pose
				&& m_currentAnimation != NetShared::AnimationEvent::AnimationType::IdleNoseScratch
				&& m_currentAnimation != NetShared::AnimationEvent::AnimationType::Yes
				&& m_currentAnimation != NetShared::AnimationEvent::AnimationType::No
				&& m_currentAnimation != NetShared::AnimationEvent::AnimationType::Wave
				&& (m_currentAnimation != NetShared::AnimationEvent::AnimationType::Landing
					|| (m_currentAnimation == NetShared::AnimationEvent::AnimationType::Landing && m_landingTimer >= 0.5f)
					&& m_currentAnimation != NetShared::AnimationEvent::AnimationType::JumpStart)
				)
			{
				changeAnimation(NetShared::AnimationEvent::AnimationType::Idle);
			}
		}

		// apply velocity to movement
		if (isAlive()) {
			physx::PxFilterData queryFilterData(FilterGroups::GROUP0 | FilterGroups::GROUP2, 0, 0, 0);
			physx::PxControllerFilters filters(&queryFilterData);
			move(getVelocity() * (float)dt, (float)dt, filters);
		}

		camera.setPosition(getPosition() + float3(0, 0.1f, 0));
		m_timeNotOnGround += (float)dt;
		if (isOnGround())
		{
			setVelocity(float3::Zero); // reset velocity
			m_timeNotOnGround = 0;
		}

		// update weapon switching
		updateWeaponSwitching(dt);

		// set equipped tools
		if (m_explosionTool)
			m_explosionTool->setEquipped(isAlive() && isWeaponActive(ActiveWeaponTool::ExplosiveTool));
		if (m_movementTool)
			m_movementTool->setEquipped(isAlive()); // always equipped when alive
		if (m_meleeTool)
			m_meleeTool->setEquipped(isAlive() && isWeaponActive(ActiveWeaponTool::MeleeTool));

		// Update Explosion Tool
		if (m_explosionTool.get()) {
			//float3 bobbingOffset;
			//if (!m_explosionTool->isActive()) {
			//	bobbingOffset = m_toolBobbingPosOffset; // apply bobbing if idle
			//}
			m_explosionTool->setPosition(camera.getPosition());
			m_explosionTool->setRotation(camera.getRotation());
			m_explosionTool->update(dt);
		}
		// Update Movement Tool
		if (m_movementTool.get()) {
			m_movementTool->setPosition(camera.getPosition() + m_toolBobbingPosOffset);
			m_movementTool->setRotation(camera.getRotation());
			m_movementTool->update(dt);

			// Handle animation for grapple
			if (m_movementTool->isMovementActive() && m_movementTool->getToolType() == MovementToolType::Grapple) {
				if (m_pickaxeTimer > 0.1 && m_currentAnimation != NetShared::AnimationEvent::AnimationType::Grapple && m_currentAnimation != NetShared::AnimationEvent::AnimationType::Dig)
				{
					changeAnimation(NetShared::AnimationEvent::AnimationType::Grapple, 1.0f);
				}
			}
		}
		// Update Melee Tool
		if (m_meleeTool.get()) {
			float3 bobbingOffset;
			if (!m_meleeTool->isActive()) {
				bobbingOffset = m_toolBobbingPosOffset; // apply bobbing if idle
			}
			m_meleeTool->setPosition(camera.getPosition() + bobbingOffset);
			m_meleeTool->setRotation(camera.getRotation());
			m_meleeTool->update(dt);
		}

		m_laserCannon->setPosition(camera.getPosition());
		m_laserCannon->setOrientation(getForward(), getRight());
		m_mineralMagnet->setPosition(camera.getPosition());
		m_mineralMagnet->setOrientation(getForward(), getRight());

		///////////////////// DEBUG stuff /////////////////////
		if (IO::keyPressed(DirectX::Keyboard::D1))
		{
			if (m_laserCannon->isActive())
			{
				m_laserCannon->deactivate();
			}
			else
			{
				m_laserCannon->activate();
			}
		}

		if (IO::keyPressed(DirectX::Keyboard::D2))
		{
			float3 nukePos = getPosition() + getUp() * -0.12f;
			std::shared_ptr<GameObject> nukePtr = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_Nuke, nukePos);
			NuclearBomb* heldDynamitePtr = static_cast<NuclearBomb*>(nukePtr.get());
			heldDynamitePtr->init(m_playerId);

			heldDynamitePtr->setRotation(getRotation());
			heldDynamitePtr->setPosition(nukePos);
			heldDynamitePtr->setColor(getPlayerState()->getData().teamColor);

			float3 throwVec = getForward() + float3(0.0f, 0.4f, 0.0f);
			throwVec.Normalize();

			heldDynamitePtr->physicsActive(true);
			heldDynamitePtr->setHeld(false);
			heldDynamitePtr->addForce(throwVec * 500.0f);
			heldDynamitePtr->ignite();
		}

		if (IO::keyPressed(DirectX::Keyboard::D3))
		{
			if (m_mineralMagnet->isActive())
			{
				m_mineralMagnet->deactivate();
			}
			else
			{
				m_mineralMagnet->activate();
			}
		}

		if (IO::keyPressed(DirectX::Keyboard::D4))
		{
			float3 drillMissilePos = getPosition() + getUp() * -0.12f;
			std::shared_ptr<GameObject> drillMissilePtr = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_drillMissile, drillMissilePos);
			DrillMissile* helddrillMissilePtr = static_cast<DrillMissile*>(drillMissilePtr.get());
			helddrillMissilePtr->init(m_playerId);

			helddrillMissilePtr->setRotation(getRotation());
			helddrillMissilePtr->setPosition(drillMissilePos);

			float3 throwVec = getForward() + float3(0.0f, 0.4f, 0.0f);
			throwVec.Normalize();

			helddrillMissilePtr->activate();
		}
		///////////////// End of DEBUG stuff /////////////////
	}

	sendMineralsToHUD();

	{ // update headlamp
		m_headlamp.setPosition(camera.getPosition());
		m_headlamp.setDirection(camera.getForward());
		float interpolationSign = (getScene()->m_mc->isScannerActive() ? -1.f : 1.f);
		m_headlampFadeTimer = Clamp<float>(m_headlampFadeTimer + (float)dt * interpolationSign, 0.f, m_headlampFadeDuration);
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

	// Sync enemy
	if (m_playerState) {
		UpdateEnemyData data;
		data.position = Graphics::getInstance()->getActiveCamera().getPosition();
		data.rotation = Graphics::getInstance()->getActiveCamera().getRotation();
		data.direction = float3(0, 0, 1);
		data.animation = m_syncAnimation;
		m_playerState->updateEnemy(data);
	}

	handleRegeneration();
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
		if (m_airTime > m_airTimeLimit)
		{
			float3 impactVelocity = getVelocity();

			changeAnimation(NetShared::AnimationEvent::AnimationType::Landing, 1.0f);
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

DirectX::BoundingBox PlayerClient::getLocalBoundingBox() const
{
	return DirectX::BoundingBox();
}

bool PlayerClient::isPowerupActive(PowerupType type) const
{
	return m_powerupStates[(size_t)type];
}

void PlayerClient::changeAnimation(NetShared::AnimationEvent::AnimationType enumType, float speed)
{

	if (m_currentAnimation != enumType)
	{
		//Ugly code, was a quick fix
		if (enumType == -2)
		{
			m_currentAnimation = NetShared::AnimationEvent::AnimationType::Idle;
			NetShared::AnimationEvent animation;
			animation.playerId = Network::getInstance()->getClientId();
			animation.type = enumType;
			animation.animationSpeed = speed;
			m_syncAnimation = animation;

		}
		else if (m_currentAnimation != 1)
		{
			m_currentAnimation = enumType;
			NetShared::AnimationEvent animation;
			animation.playerId = Network::getInstance()->getClientId();
			animation.type = enumType;
			animation.animationSpeed = speed;
			m_syncAnimation = animation;

		}
		else if (m_currentAnimation == 1 && isAlive())
		{
			m_currentAnimation = enumType;
			NetShared::AnimationEvent animation;
			animation.playerId = Network::getInstance()->getClientId();
			animation.type = enumType;//NetShared::AnimationEvent::AnimationType::Sprint;
			animation.animationSpeed = speed;
			m_syncAnimation = animation;
		}
	}
	if (m_currentAnimation == NetShared::AnimationEvent::AnimationType::Sprint && enumType == NetShared::AnimationEvent::AnimationType::Sprint)
	{
		m_currentAnimation = enumType;
		NetShared::AnimationEvent animation;
		animation.playerId = Network::getInstance()->getClientId();
		animation.type = enumType;
		animation.animationSpeed = speed;
		m_syncAnimation = animation;
	}
}

void PlayerClient::setPowerupPickUp(bool state)
{
	m_isPickingUpPowerups = state;
}

bool PlayerClient::isPickingUpPowerups() const
{
	return m_isPickingUpPowerups;
}

bool PlayerClient::isJumping() const
{
	return m_jumpedDuringFrame;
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
	changeAnimation(NetShared::AnimationEvent::AnimationType::Die, 0.8f);
	// Handle Explosion Tool on Death
	if (m_explosionTool.get())
		m_explosionTool->reset(); // reset on death
	if (m_movementTool.get())
		m_movementTool->reset(); // reset on death
	if (m_meleeTool.get())
		m_meleeTool->reset(); // reset on death
	m_knockbackFrictionTimer = 0.0f;

	m_laserCannon->stop();
	m_mineralMagnet->stop();

	PlayerDeadEvent event;
	event.dead = true;
	event.timer = 5.f; // hardcoded value (PlayerState responsible for respawning)
	event.inventoryScore = getBagScore();
	event.dispatch();

	setPosition(float3(getScene()->m_mc->getScale().x / 2.f, getScene()->m_mc->getScale().y / 2.f, -5));
	Graphics::getInstance()->getCamera(0).setRotation(DirectX::SimpleMath::Quaternion());
}

void PlayerClient::onRespawn()
{
	Scene* scene = SceneItem::getScene();
	float3 respawnPoint = scene->m_mc->getStructurePoints().at(rand() % scene->m_mc->getStructurePoints().size()).pos;
	setPosition(respawnPoint);

	PlayerDeadEvent event;
	event.dead = false;
	event.timer = 0;
	event.dispatch();

	// Unsure why this is needed. Keeping old code for now.
	changeAnimation(NetShared::AnimationEvent::AnimationType::Throw, 1.0f); // Throw is not in game, only to signal going from dead to alive for now 
}

void PlayerClient::onRegenerate(bool isStarting)
{
	m_regenerateState = (isStarting ? RegenerateState::Begin : RegenerateState::End);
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
