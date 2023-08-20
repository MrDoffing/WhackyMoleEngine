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

PlayerClient::PlayerClient()
{
	m_onGround = false;
	m_landed = false;
	m_dead = false;
	m_haveAttacked = false;
	m_maxHealth = 100.0f;
	m_currentHealth = m_maxHealth;
	m_respawnCooldown = 5.0f;
	m_characterController = nullptr;

	m_pickaxe.setTransform(float3(0.f), DirectX::SimpleMath::Quaternion(), this->getScale());
	setId();

	m_headlamp.setLightCookie(m_headlampLightCookie);

	m_takeDamageSound.createSound("squeak");
	m_regenHealthSound.createSound("regenHum");
	m_regenHealthSound.setEffects(false);

	m_quickPickIdle.createSound("ChainsawIdle");
	m_quickPickActive.createSound("ChainsawActive");
	m_quickPickActive.setVolume(0.8f);

	attach<Event_PowerupPickup_QuickPick>();
	attach<Event_PowerupPickup_Cluster>();
	attach<Event_PowerupPickup_QuickGrapple>();
	attach<Event_PowerupPickup_EnemyOnScanner>();
	attach<PlayerNearDepositStationEvent>();
}

PlayerClient::~PlayerClient()
{
}

void PlayerClient::_draw(const float4x4& matrix)
{
	if (!m_dead && Client::getInstance()->m_gameState != ClientGameState::spectateGame)
	{
		m_pickaxe.draw();
		m_grapplingHook.draw();
		m_headlamp.draw();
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

	//	float radius = m_headlamp.getRadius();
	//	if (ImGui::SliderFloat("Radius", &radius, 0, 10))
	//		m_headlamp.setRadius(radius);
	//}
	//ImGui::End();
}

void PlayerClient::sendHookReachabilityToHUD()
{
	GrapplingReachabilityEvent event;
	event.reachability = m_grapplingHook.getHookGrabability();
	event.dispatch();
}

void PlayerClient::sendHookCooldownToHUD()
{
	GrapplingCooldownEvent event;
	event.percentage = m_grapplingHook.getCooldown();
	event.dispatch();
}

void PlayerClient::sendHookChargesToHUD()
{
	GrapplingChargeEvent event;
	event.chargesRemaining = m_grapplingHook.getRemainingCharges();
	event.dispatch();
}

// Whenever player health gets changed we have to send out that information 
void PlayerClient::sendHealthFeedback()
{
	// If player took damage, send feedback to the user
	if (this->m_currentHealth > Client::getInstance()->m_playerHealth)
	{
		m_takeDamageSound.play();
		RenderDamageFlashEvent event;
		event.dispatch();

		m_regenTimer = 0.0;
	}
	// Set health and send event to update the HUD
	this->m_currentHealth = Client::getInstance()->m_playerHealth;
	DelegatePlayerHealthEvent event;
	event.currentHealth = this->m_currentHealth;
	event.maxHealth = m_maxHealth;
	event.dispatch();
}

// Whenever player minerals gets changed we have to send out that information 
void PlayerClient::sendMineralsToHUD()
{
	DelegatePlayerInventoryEvent event;
	if (Client::getInstance()->m_gameState == ClientGameState::offline)
		event.mineralInventory = m_sandboxInventory;
	else
	{
		event.mineralInventory = Client::getInstance()->m_playerScoreInventory;
		event.mineralBank = Client::getInstance()->m_playerScoreBank;
	}
	event.dispatch();
}

void PlayerClient::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (Event_PowerupPickup_QuickPick::getEventID() == id)
	{
		m_powerupTimeQuickPick = m_powerupDurationQuickPick;
		m_pickaxe.load("pickaxe_gold.fbx");
	}
	if (Event_PowerupPickup_Cluster::getEventID() == id)
	{
		m_powerupTimeCluster = m_powerupDurationCluster;
	}
	if (Event_PowerupPickup_QuickGrapple::getEventID() == id)
	{
		m_powerupTimeQuickGrapple = m_powerupDurationQuickGrapple;
		m_grapplingHook.setInfiniteRange(true);
		m_grapplingHook.setChangesToMax();
	}
	if (Event_PowerupPickup_EnemyOnScanner::getEventID() == id)
	{
		m_powerupTimeEnemyOnScanner = m_powerupDurationEnemyOnScanner;
		SceneItem::getScene()->m_mc->setScannerPowerupState(true);
	}
	if (PlayerNearDepositStationEvent::getEventID() == id)
	{
		const PlayerNearDepositStationEvent* v = static_cast<const PlayerNearDepositStationEvent*>(e);
		m_depositEffect.setIfDepositing(v->depositing);
		m_depositEffect.setTarget(v->depositStationPosition + float3(0, 0.2f, 0));
	}
}

void PlayerClient::initialize()
{
	m_characterController = Physics::get()->createCharacterController(this, this);

	m_grapplingHook.link(SceneItem::getScene());
	m_characterController->getActor()->userData = nullptr;
	m_characterController->getActor()->setName("Player");

	m_diggingParticles = SceneItem::getScene()->createGameObject<ParticleSystem>();
	m_diggingParticles->loadPreset("digging");

	m_depositEffect.link(getScene());
	m_depositEffect.init();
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
		offset *= 0.03f * min(1, walkingSpeed);

		// position offset
		m_toolBobbingPosOffset = float3::Transform(offset, getRotationMatrix());
		m_toolBobbingPosOffsetStartReturn = m_toolBobbingPosOffset;
	}
	else
	{
		m_toolBobbingPosAnimationValue = 0.f;
		m_toolBobbingPosReturnAnimationValue += (float)dt * 5.f;
		m_toolBobbingPosOffset = Lerp(m_toolBobbingPosOffsetStartReturn, float3(0.f), min(m_toolBobbingPosReturnAnimationValue, 1));
	}
}

void PlayerClient::update(double dt)
{
	if (m_currentAnimation != Client::getInstance()->m_currentAnimation.type)
	{
		m_currentAnimation = Client::getInstance()->m_currentAnimation.type;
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
			horizontalMovement = float3(
				float(Controls::controlDown(Controls::RIGHT) - Controls::controlDown(Controls::LEFT)),
				0,
				float(Controls::controlDown(Controls::FORWARD) - Controls::controlDown(Controls::BACKWARD)));

			horizontalMovement.Normalize();

			if (gp->leftStickX() != 0.0f || gp->leftStickY() != 0.0f)
			{
				Controls::setUsingGamePad(true);
				horizontalMovement = float3(gp->leftStickX(), 0, gp->leftStickY());
			}

			jump = Controls::controlDown(Controls::JUMP);

			if (jump)
				changeAnimation(NetShared::AnimationEvent::AnimationType::JumpStart);

			// Rotation (delta time should not be applied here)
			DirectX::XMINT2 mouseMovement = io->getMouseMovement();
			float3 rotation = VectorToEulerAngles(camera.getForward());

			if (mouseMovement.x != 0 || mouseMovement.y != 0)
			{
				Controls::setUsingGamePad(false);
				rotation.y += (mouseMovement.x * m_rotationSpeed * io->getMouseSensitivity());
				rotation.x += (mouseMovement.y * m_rotationSpeed * io->getMouseSensitivity());
			}
			else if (gp->rightStickX() != 0.0f || gp->rightStickY() != 0.0f)
			{
				Controls::setUsingGamePad(true);
				float controllerRotationSpeed = float(dt) * 6.0f * gp->getControllerSensitivity();
				rotation.y += (gp->rightStickX() * controllerRotationSpeed);
				rotation.x += (gp->rightStickY() * -controllerRotationSpeed);
			}

			rotation.x = Clamp(rotation.x, 0.999f * -DirectX::XM_PI / 2, 0.999f * DirectX::XM_PI / 2);
			setYawPitchRoll(rotation.y, rotation.x, rotation.z);
			camera.setYawPitchRoll(rotation.y, rotation.x, rotation.z);

		}
		// tool bobbing
		if (jump)
			m_timeNotOnGround = 990.f; // definetly not onground false negative
		updateToolBobbing(dt);

		float3 forward = camera.getForward();
		forward.y = 0;
		forward.Normalize();
		float3 right = camera.getRight();

		if (isOnGround())
		{
			// horizontal movement
			m_velocity += forward * horizontalMovement.z * m_movementSpeed +
				right * horizontalMovement.x * m_movementSpeed;

			// jumping
			if (jump)
			{
				m_velocity.y = m_jumpForce;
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
				float speedInDir = m_velocity.Dot(desiredDirection);
				float3 flatVelocity = m_velocity - speedInDir * desiredDirection;
				if (speedInDir < m_desiredSpeedInAir)
				{
					float speedDiff = m_desiredSpeedInAir - speedInDir;
					float newSpeed = speedInDir + speedDiff * (1 - (float)pow(m_inAirAcceleration, dt));
					m_velocity = flatVelocity + newSpeed * desiredDirection;
				}
			}

			// jumping
			if (m_jumpTimer > 0 && jump)
			{
				m_jumpTimer = 0; // nullify jump timer after jump
				m_velocity.y = m_jumpForce; // set jump force

			}
			m_jumpTimer = Clamp<float>(m_jumpTimer - (float)dt, 0, 1); // reduce jump timer when in air
			if (m_pickaxeTimer > 0.1 && !isOnGroundContinuous(0.3f) && m_currentAnimation != NetShared::AnimationEvent::AnimationType::Landing && m_currentAnimation != NetShared::AnimationEvent::AnimationType::JumpStart
				&& m_currentAnimation != NetShared::AnimationEvent::AnimationType::Falling
				&& m_currentAnimation != NetShared::AnimationEvent::AnimationType::Die)
				changeAnimation(NetShared::AnimationEvent::AnimationType::Falling, 1.0f);


			// Hook Dash
			bool hookGrabbed = m_grapplingHook.getHookState() == GrapplingHook::HookState::Hook_Grabbed;
			if (hookGrabbed && Controls::controlPressed(Controls::JUMP))
			{

				m_grapplingHook.retractHook(); // force to retract hook
				float3 jumpDirection = forward * horizontalMovement.z + right * horizontalMovement.x + float3(0, 1, 0) * 1.f;
				jumpDirection.Normalize();
				float currForceInJumpDir = m_velocity.Dot(jumpDirection);
				// dash if current force isnt greater than dash force
				if (currForceInJumpDir < m_dashForce)
				{
					m_velocity -= jumpDirection * currForceInJumpDir; // remove current force in direction
					m_velocity += jumpDirection * m_dashForce; // add force in direction (dash)
				}
			}

			// apply gravity
			float gravity = 9.82f;
			m_velocity.y -= gravity * (float)dt;

		}

		m_landingTimer += (float)dt;
		m_pickaxeTimer += (float)dt;
		if (/*!m_pickaxe.isAnimationPlaying()*/ m_pickaxeTimer > 0.1 && !m_dead)
		{
			if ((abs(m_velocity.x) >= 0.05 || abs(m_velocity.z) >= 0.05) && isOnGroundContinuous())
			{
				changeAnimation(NetShared::AnimationEvent::AnimationType::Sprint, m_velocity.Length());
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
		if (!m_dead)
			move(m_velocity * (float)dt, (float)dt);

		camera.setPosition(getPosition() + float3(0, 0.1f, 0));
		m_timeNotOnGround += (float)dt;
		if (isOnGround())
		{
			m_velocity.x = 0;
			m_velocity.z = 0;
			m_timeNotOnGround = 0;
		}
	}

	sendHealthFeedback();
	sendMineralsToHUD();
	regenerateHealth(dt);

	if (Client::getInstance()->m_playerHealth > 0)
	{
		m_respawned = false;
		m_dead = false;
	}

	if (Client::getInstance()->m_playerHealth <= 0 && m_dead == false && m_respawned == false)
	{
		dropMinerals();
		Scene* scene = SceneItem::getScene();
		m_dead = true;
		m_respawnCooldown = 5.0f;
		setRespawnPoint(scene->m_mc->getStructurePoints().at(rand() % scene->m_mc->getStructurePoints().size()).pos);
		changeAnimation(NetShared::AnimationEvent::AnimationType::Die, 0.8f);
	}

	if (m_dead)
	{
		if (m_respawnCooldown <= 0)
		{
			if (!m_respawned)
			{
				m_respawned = true;
				m_dead = false;
				changeAnimation(NetShared::AnimationEvent::AnimationType::Throw, 1.0f); // Throw is not in game, only to signal going from dead to alive for now 
				respawn();
				m_tempSaveMineralValue = 0;
			}
		}
		else
		{
			m_respawnCooldown -= (float)dt;
			PlayerDeadEvent event;
			event.dead = true;
			event.timer = m_respawnCooldown;
			event.inventoryScore = m_tempSaveMineralValue;
			event.dispatch();

			setPosition(float3(Client::getInstance()->m_lobbySettings.mapsize / 2, Client::getInstance()->m_lobbySettings.mapsize / 2, -5));
			Graphics::getInstance()->getCamera(0).setRotation(DirectX::SimpleMath::Quaternion());

			m_powerupTimeCluster = 0.0;
			m_powerupTimeQuickPick = 0.0;
			m_powerupTimeQuickGrapple = 0.0;
			m_powerupTimeEnemyOnScanner = 0.0;
		}
	}

	// Pickaxe
	float powerupMultiplier = isPowerupActive(PowerupType::FastPick) ? m_quickPickMultiplier : 1;

	m_pickaxe.setPosition(camera.getPosition() + m_toolBobbingPosOffset);
	m_pickaxe.setRotation(camera.getRotation());
	m_pickaxe.update(dt * powerupMultiplier);
	onPickaxeSwing();

	// Grappling Hook
	m_grapplingHook.setPosition(camera.getPosition() + m_toolBobbingPosOffset);
	m_grapplingHook.setRotation(camera.getRotation());
	if (Controls::getInstance()->controlDown(Controls::ControlFunction::GRAPPLE) && io->getMouseMode() == DirectX::Mouse::MODE_RELATIVE)
	{
		m_grapplingHook.activate();
		if (m_pickaxeTimer > 0.1 && m_currentAnimation != NetShared::AnimationEvent::AnimationType::Grapple && m_currentAnimation != NetShared::AnimationEvent::AnimationType::Dig)
		{

			changeAnimation(NetShared::AnimationEvent::AnimationType::Grapple, 1.0f);

		}
	}
	m_grapplingHook.update(dt);

	// Update Powerup durations
	updatePowerupTimes(dt);

	//Play quick pick sound
	if (isPowerupActive(PowerupType::FastPick))
	{
		if (m_pickaxe.isAnimationPlaying())
		{
			if (m_quickPickIdle.isPlaying())
				m_quickPickIdle.pause();
			m_quickPickActive.play(true);
		}
		else
		{
			if (m_quickPickActive.isPlaying())
				m_quickPickActive.pause();
			m_quickPickIdle.play(true);
		}
	}
	else
	{
		if (m_quickPickIdle.isPlaying())
			m_quickPickIdle.pause();
		if (m_quickPickActive.isPlaying())
			m_quickPickActive.pause();
	}

	// HUD information
	sendHookCooldownToHUD();
	sendHookChargesToHUD();
	sendHookReachabilityToHUD();
	checkForMineralDrop();
	m_headlamp.setPosition(camera.getPosition());
	m_headlamp.setDirection(camera.getForward());


	if (m_onGround && m_landed)
	{
		gp->startLandingVibration();
		m_landed = false;
	}

	// update mineral depositing effect
	m_depositEffect.setPosition(getPosition() + float3(0, 0.25f, 0));
	m_depositEffect.update(dt);

}

void PlayerClient::applyForce(float3 force)
{
	m_velocity += force;
}

void PlayerClient::setVelocity(float3 force)
{
	m_velocity = force;
}

std::string PlayerClient::getName()
{
	return m_name;
}

float PlayerClient::getMaxHealth() const
{
	return m_maxHealth;
}

int PlayerClient::getId()
{
	return m_playerId;
}

float3 PlayerClient::getVelocity() const
{
	return m_velocity;
}

bool PlayerClient::isOnGround()
{
	return m_onGround;
}

bool PlayerClient::isOnGroundContinuous(float time)
{
	return m_timeNotOnGround < time;
}

bool PlayerClient::isAlive()
{
	return !m_dead;
}

void PlayerClient::hideTools(bool hide)
{
	//m_pickaxe.setVisibility(!hide);
	//m_grapplingHook.setVisibility(!hide);
}

void PlayerClient::respawn()
{
	Client::getInstance()->respawn();
	setPosition(m_respawnPoint);

	PlayerDeadEvent event;
	event.dead = false;
	event.timer = 0;
	event.dispatch();

	sendHealthFeedback();
	sendMineralsToHUD();
}

void PlayerClient::takeDamage(float damage, int source, int target, NetShared::DamageType damageType)
{
	Client::getInstance()->dealDamageToPlayer(Client::getInstance()->m_clientId, damage, source, damageType);
	sendHealthFeedback();
}

void PlayerClient::setName(std::string name)
{
	m_name = name;
}

void PlayerClient::setMinerals(int nrOfMinerals)
{
	sendMineralsToHUD();
}

void PlayerClient::addMinerals(int nrOfMinerals)
{
	if (Client::getInstance()->m_gameState == ClientGameState::offline)
		m_sandboxInventory += nrOfMinerals;
	else
		Client::getInstance()->addScore(nrOfMinerals);
	sendMineralsToHUD();
}

void PlayerClient::setId()
{
	m_playerId = Client::getInstance()->m_clientId;
}

void PlayerClient::setRespawnPoint(float3 p)
{
	m_respawnPoint = p;
}


void PlayerClient::move(float3 dir, float dt, physx::PxControllerFilters filter)
{
	physx::PxVec3 disp(dir.x, dir.y, dir.z);

	m_collisionsOnMove = false; // reset
	const physx::PxU32 flags = m_characterController->move(disp, 0.0001f, dt, filter);	// filter properties is right now set to NULL. elapsedTime doesn't seem to do anything

	// Check landing
	bool flatGround = m_latestCollisionNormal.Dot(float3(0, 1, 0)) > m_slopeLimit; // is on flat ground
	bool hookGrabbed = m_grapplingHook.getHookState() == GrapplingHook::HookState::Hook_Grabbed;

	if ((flags & physx::PxControllerCollisionFlag::eCOLLISION_DOWN) && flatGround && !hookGrabbed)
	{
		if (m_airTime > m_airTimeLimit)
		{
			changeAnimation(NetShared::AnimationEvent::AnimationType::Landing, 1.0f);
			m_landingTimer = 0.f;
			m_landed = true;
		}

		m_airTime = 0.0f;
		m_onGround = true;
	}
	else
	{
		m_airTime += dt;
		m_onGround = false;
	}

	physx::PxControllerFilters();
	physx::PxExtendedVec3 newPosition = m_characterController->getPosition();
	Transformation::setPosition(float3((float)newPosition.x, (float)newPosition.y, (float)newPosition.z));
}

void PlayerClient::setPosition(float3 position)
{
	Transformation::setPosition(position);
	m_characterController->setPosition(physx::PxExtendedVec3(position.x, position.y, position.z));
}

void PlayerClient::onShapeHit(const physx::PxControllerShapeHit& hit)
{
	// remove velocity force against normal
	float3 normal = float3(hit.worldNormal.x, hit.worldNormal.y, hit.worldNormal.z);
	m_velocity -= normal * m_velocity.Dot(normal);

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

bool PlayerClient::isPowerupActive(PowerupType type) const
{
	return getPowerupTimer(type) > 0;
}

double PlayerClient::getPowerupTimer(PowerupType type) const
{
	switch (type)
	{
	case PowerupType::Cluster:
		return m_powerupTimeCluster;
		break;
	case PowerupType::FastPick:
		return m_powerupTimeQuickPick;
		break;
	case PowerupType::QuickGrapple:
		return m_powerupTimeQuickGrapple;
		break;
	case PowerupType::EnemyOnScanner:
		return m_powerupTimeEnemyOnScanner;
		break;
	}
	std::cout << "warning: PlayerClient::getPowerupTimer: no type match\n";
	return -1.0;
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
			animation.playerId = Client::getInstance()->m_clientId;
			animation.type = enumType;
			animation.animationSpeed = speed;
			Client::getInstance()->m_currentAnimation = animation;

		}
		else if (m_currentAnimation != 1)
		{
			m_currentAnimation = enumType;
			NetShared::AnimationEvent animation;
			animation.playerId = Client::getInstance()->m_clientId;
			animation.type = enumType;
			animation.animationSpeed = speed;
			Client::getInstance()->m_currentAnimation = animation;

		}
		else if (m_currentAnimation == 1 && m_dead == false)
		{
			m_currentAnimation = enumType;
			NetShared::AnimationEvent animation;
			animation.playerId = Client::getInstance()->m_clientId;
			animation.type = enumType;//NetShared::AnimationEvent::AnimationType::Sprint;
			animation.animationSpeed = speed;
			Client::getInstance()->m_currentAnimation = animation;
		}
	}
	if (m_currentAnimation == NetShared::AnimationEvent::AnimationType::Sprint && enumType == NetShared::AnimationEvent::AnimationType::Sprint)
	{
		m_currentAnimation = enumType;
		NetShared::AnimationEvent animation;
		animation.playerId = Client::getInstance()->m_clientId;
		animation.type = enumType;
		animation.animationSpeed = speed;
		Client::getInstance()->m_currentAnimation = animation;
	}
}

double PlayerClient::getClusterDuration()
{
	return m_powerupDurationCluster;
}

double PlayerClient::getQuickGrappleDuration()
{
	return m_powerupDurationQuickGrapple;
}

double PlayerClient::getQuickPickDuration()
{
	return m_powerupDurationQuickPick;
}

double PlayerClient::getEnemyOnScannerDuration()
{
	return m_powerupDurationEnemyOnScanner;
}

physx::PxRaycastBuffer PlayerClient::hitscanRay()
{
	physx::PxScene* scene = Physics::get()->getScene();

	Camera& camera = Graphics::getInstance()->getCamera(0);
	bool hit;

	physx::PxRaycastHit hitBuffer[50];
	physx::PxRaycastBuffer raycastHit(hitBuffer, 50);
	float3 pos = this->getPosition();
	float3 dir = camera.getForward();
	float offset = m_pickaxe.getOffset();
	float3 offsetPos = pos + (dir * offset);
	physx::PxVec3 startPos(physx::PxVec3(offsetPos.x, offsetPos.y, offsetPos.z));
	physx::PxVec3 direction(dir.x, dir.y, dir.z);
	float range = m_pickaxe.getRange();
	hit = scene->raycast(startPos, direction, range, raycastHit);

	return raycastHit;
}

physx::PxSweepBuffer PlayerClient::hitscanSphere()
{
	physx::PxScene* scene = Physics::get()->getScene();

	Camera& camera = Graphics::getInstance()->getCamera(0);
	bool hit;

	physx::PxSweepHit hitBuffer[50];
	physx::PxSweepBuffer sweepHit(hitBuffer, 50);
	physx::PxSphereGeometry sweepSphere(m_pickaxe.getRadius());
	float3 pos = this->getPosition();
	float3 dir = camera.getForward();
	float offset = m_pickaxe.getOffset();
	float3 offsetPos = pos + (dir * offset);
	physx::PxTransform startPos(physx::PxVec3(offsetPos.x, offsetPos.y, offsetPos.z));
	physx::PxVec3 direction(dir.x, dir.y, dir.z);
	float range = m_pickaxe.getRange();
	hit = scene->sweep(sweepSphere, startPos, direction, range, sweepHit);

	return sweepHit;
}

physx::PxSweepBuffer PlayerClient::hitscanSphere(float radius, float offset, float range)
{
	physx::PxScene* scene = Physics::get()->getScene();
	Camera& camera = Graphics::getInstance()->getCamera(0);
	bool hit;

	physx::PxSweepBuffer sweepHit;
	physx::PxSphereGeometry sweepSphere(radius);
	float3 pos = this->getPosition();
	float3 dir = camera.getForward();
	float3 offsetPos = pos + (dir * offset);
	physx::PxTransform startPos(physx::PxVec3(offsetPos.x, offsetPos.y, offsetPos.z));
	physx::PxVec3 direction(dir.x, dir.y, dir.z);
	hit = scene->sweep(sweepSphere, startPos, direction, range, sweepHit);

	return sweepHit;
}

void PlayerClient::onPickaxeSwing()
{
	//Swing pickaxe
	if (Controls::controlDown(Controls::DIG) && !m_pickaxe.isAnimationPlaying() && IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE)
	{
		if (/*(m_pickaxeTimer > 0.5 || isPowerupActive(PowerupType::FastPick)) &&*/ m_currentAnimation != NetShared::AnimationEvent::AnimationType::Dig)
		{

			if (isPowerupActive(PowerupType::FastPick))
			{
				changeAnimation(NetShared::AnimationEvent::AnimationType::Dig, 7.f);
			}
			else
			{
				changeAnimation(NetShared::AnimationEvent::AnimationType::Dig, 3.f);
			}

			m_pickaxeTimer = 0.f;

		}
		m_pickaxe.startAnimation(true);
	}

	if (m_pickaxe.isAttacking())
	{
		if (!m_haveAttacked)
		{
			//Do a raycast to identiy if minerals was hit
			if (!raycastForHitables())
			{
				pickaxeDestroyTerrain();
			}

			//Do a sweep for enemy hit detection
			sweepForEnemyPlayers();

			// damage worms
			damageRayWorms();

			m_haveAttacked = true;
		}
	}
	else
	{
		m_haveAttacked = false;
	}
}

// Right now we just call a destruction sphere whenever the player swings, no matter if it hit someting or not
// This function should propably be redone a bit to only run whenever the player hits something
void PlayerClient::pickaxeDestroyTerrain()
{
	AudioController* ac = AudioController::getInstance();
	Scene* scene = SceneItem::getScene();
	Camera& camera = Graphics::getInstance()->getActiveCamera();

	// Set destruction data
	NetShared::Explosion pickaxeDestruction;
	pickaxeDestruction.position = camera.getPosition() + camera.getForward() * 0.3f;
	pickaxeDestruction.position += camera.getUp() * 0.15f;
	pickaxeDestruction.radius = 0.4f;

	// raycast variables
	float3 rayPoint = camera.getPosition();
	float3 rayDirection = camera.getForward();
	int closestType = 0;
	float closestDistance = -1;

	// raycast borders
	float borderRayDistance = pickaxeDestruction.radius * 2.0f;
	float3 borderIntersectionPoint, borderIntersectionNormal;
	const std::vector<std::shared_ptr<ImpenetrableBox>>& borders = *scene->getGameObjects<ImpenetrableBox>();
	for (size_t i = 0; i < borders.size(); i++)
	{
		if (borders[i]->raycast(rayPoint, rayDirection, borderRayDistance, borderIntersectionPoint, borderIntersectionNormal))
		{
			if (closestDistance == -1 || borderRayDistance < closestDistance)
			{
				closestDistance = borderRayDistance;
				closestType = 2;
			}
		}
	}

	// If player is hitting the terrain
	float rayDistance = pickaxeDestruction.radius * 2.0f;
	float3 intersectionPoint, intersectionNormal;
	if (scene->m_mc->raycast(rayPoint, rayDirection, rayDistance, intersectionPoint, intersectionNormal) && rayDistance < borderRayDistance)
	{
		if (closestDistance == -1 || rayDistance < closestDistance)
		{
			closestDistance = rayDistance;
			closestType = 1;
		}
	}

	// do behavior depending on closest raycast
	switch (closestType)
	{
	case 1: // terrain
	{
		// Place and start digging particles
		ac->quickPlay3D("rock_hit", intersectionPoint, 1.0f, RandomFloat(0.8f, 1.2f));

		m_diggingParticles->setPosition(intersectionPoint);
		m_diggingParticles->lookTo(intersectionNormal);
		m_diggingParticles->burst();

		//GamePad vibration
		GP::getInstance()->startDigVibration();

		// Destroy the terrain
		scene->m_mc->destroySphere(intersectionPoint, pickaxeDestruction.radius);

		pickaxeDestruction.position = intersectionPoint;
		Client::getInstance()->addExplosion(pickaxeDestruction);
		break;
	}
	case 2: // border
	{
		float pitch = RandomFloat(0.8f, 1.0f);
		ac->quickPlay3D("metal_hit", intersectionPoint, 1.0f, pitch);
		break;
	}
	default:
	{
		break;
	}
	}
}

bool PlayerClient::raycastForHitables()
{
	Camera& camera = Graphics::getInstance()->getCamera(0);
	float3 pos = camera.getPosition();
	float3 dir = camera.getForward();

	float distance = 0.84f;
	float3 intersectionPos;
	float3 intersectionNorm;

	bool objectHit = false;

	Scene* scene = SceneItem::getScene();
	Profiler::start("ray - mineral");
	const std::vector<std::shared_ptr<Mineral>>* minerals = scene->getGameObjects<Mineral>();
	for (int m = 0; m < minerals->size(); m++)
	{
		bool hit = minerals->at(m)->mineralRaycast(pos, dir, distance, intersectionPos, intersectionNorm);
		if (hit)
		{
			objectHit = true;

			// calc score gained
			int shardPre = minerals->at(m)->getRemainingShards();
			minerals->at(m)->takeDamage(11);
			int shardPost = minerals->at(m)->getRemainingShards();
			int score = shardPre - shardPost;

			// add score
			addMinerals(score);
			// send score event
			DropAmountEvent event;
			event.minerals = score;
			event.dispatch();

			GP::getInstance()->startMineralVibration();
		}
	}
	Profiler::stop();
	Profiler::start("ray - mineralbox");
	const std::vector<std::shared_ptr<PowerupBox>>* boxes = scene->getGameObjects<PowerupBox>();
	for (size_t i = 0; i < boxes->size(); i++)
	{
		bool hit = boxes->at(i)->raycast(pos, dir, distance, intersectionPos, intersectionNorm);
		if (hit)
		{
			objectHit = true;

			NetworkPowerupBox box;
			box.networkId = boxes->at(i)->getNetworkId();
			box.dmg = 11;
			box.position = boxes->at(i)->getCenterPosition();
			box.type = boxes->at(i)->getPowerupType();

			Client::getInstance()->m_tcpPacket << ClientToServer::packageType::DamagePowerupBox;
			Client::getInstance()->m_tcpPacket << box;

			GP::getInstance()->startMineralVibration();
		}
	}
	Profiler::stop();

	Profiler::start("ray - decorations");
	// Decor
	const std::vector<std::shared_ptr<DecorationObject>>* decor = scene->getGameObjects<DecorationObject>();
	for (size_t i = 0; i < decor->size(); i++)
	{
		bool hit = decor->at(i)->raycast(pos, dir, distance, intersectionPos, intersectionNorm);
		if (hit)
		{
			objectHit = true;
			int networkId = -1;

			//Client::getInstance()->m_tcpPacket << ClientToServer::packageType::DamageDecor;
			//Client::getInstance()->m_tcpPacket << networkId;

			decor->at(i)->takeDamage(false);

			GP::getInstance()->startMineralVibration();
		}
	}
	Profiler::stop();

	return objectHit;
}

void PlayerClient::sweepForEnemyPlayers()
{
	physx::PxSweepBuffer hitInfo = hitscanSphere();
	if (hitInfo.hasAnyHits())// If anything was hit
	{
		for (unsigned int i = 0; i < hitInfo.getNbTouches(); i++) //Go through all the hits
		{
			auto* actor = hitInfo.getTouch(i).actor; //Maybe we can skip this check and only check if userdata is nullptr
			if (actor != nullptr)
			{
				void* data = actor->userData;
				if (data != nullptr) // If nullptr, actor is not a gameObjet
				{
					GameObject* temp = reinterpret_cast<GameObject*>(data);
					if (temp->getClassID() == Identifier::GetClassID<EnemyPlayer>())
					{
						EnemyPlayer* tempEnemy = (EnemyPlayer*)actor->userData;
						int id = tempEnemy->getServerId();

						if (isPowerupActive(PowerupType::FastPick))
						{
							Client::getInstance()->dealDamageToPlayer(id, (m_pickaxeDamage / 5) * 2, Client::getInstance()->m_clientId, NetShared::DamageType::Pickaxe);
						}
						else
						{
							Client::getInstance()->dealDamageToPlayer(id, m_pickaxeDamage, Client::getInstance()->m_clientId, NetShared::DamageType::Pickaxe);
						}

						tempEnemy->setHit(true);
						RenderHitMarkerEvent event;
						event.dispatch();

						AudioController::getInstance()->quickPlay("bonk");

						break;
					}
				}
			}
		}
	}
	/*Camera& camera = Graphics::getInstance()->getActiveCamera();
	Scene* scene = SceneItem::getScene();
	float3 rayPoint = camera.getPosition();
	float3 rayDirection = camera.getForward();
	float distance = 10.f;
	float3 intersectionPos;
	float3 intersectionNorm;

	for (int i = 0; i < scene->m_enemyDummies.size(); i++)
	{
		if (scene->m_enemyDummies[i]->m_animated_character.m_meshAnimation->raycast(rayPoint, rayDirection, distance, intersectionPos, intersectionNorm))
		{
			int id = scene->m_enemyDummies[i]->getServerId();
			Client::getInstance()->dealDamageToPlayer(id, 15, Client::getInstance()->m_clientId, NetShared::DamageType::Pickaxe);
			scene->m_enemyDummies[i]->setHit(true);
			RenderHitMarkerEvent event;
			event.dispatch();

			AudioController* ac = AudioController::getInstance();
			SoundID enemyHitSound = ac->createSound("bonk");
			ac->play(enemyHitSound);
		}
	}	*/
}

void PlayerClient::damageRayWorms()
{
	Camera& camera = Graphics::getInstance()->getCamera(m_linkedCameraIndex);
	float3 pos = camera.getPosition();
	float3 dir = camera.getForward();

	Scene* scene = SceneItem::getScene();
	const std::vector<std::shared_ptr<Worm>>& worms = *scene->getGameObjects<Worm>();
	for (size_t i = 0; i < worms.size(); i++)
	{
		float distance = m_pickaxeRange; // pickaxe range
		float3 iPos, iNorm;
		worms[i]->damageRay(pos, dir, distance, iPos, iNorm, m_pickaxeDamage, Client::getInstance()->m_clientId);
	}
}

void PlayerClient::dropMinerals()
{
	float3 pos = this->getPosition();
	int score = Client::getInstance()->m_playerScoreInventory;
	m_tempSaveMineralValue = Client::getInstance()->m_playerScoreInventory;

	for (size_t i = 0; i < 5; i++)
	{
		// spawn mineral shard
		std::shared_ptr<MineralShard> shard = getScene()->createGameObject<MineralShard>();
		shard->setPosition(getPosition() + getForward() * 0.2f);
		shard->lookTo(float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1)));
		shard->setScale(float3(1.f) * 1.3f);
		shard->init("Mineral_type0_particle.fbx", float3((rand() % 100) * .01f, (rand() % 100) * .01f, (rand() % 100) * .01f));
		float3 force = float3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1));
		force.Normalize();
		force *= 2.f;
		shard->addForce(force);

		shard->setDropId(std::stoi(std::to_string(Client::getInstance()->m_clientId) + "0" + std::to_string(i + m_droppedShardId++)));
		shard->setOwnerId(Client::getInstance()->m_clientId);
		Client::getInstance()->addToClientMineralDropStream(shard);
	}

	if (score > 0)
	{
		Client::getInstance()->createDrop(pos, Client::getInstance()->m_playerScoreInventory);
		Client::getInstance()->addScore(-Client::getInstance()->m_playerScoreInventory);
	}
}

void PlayerClient::checkForMineralDrop()
{
	Scene* scene = SceneItem::getScene();
	const std::vector<std::shared_ptr<MineralDrop>>* mineraldrop = scene->getGameObjects<MineralDrop>();
	for (int m = 0; m < mineraldrop->size(); m++)
	{
		float distanceToDrop = DirectX::SimpleMath::Vector3::Distance(mineraldrop->at(m)->getPosition(), this->getPosition());
		if (distanceToDrop <= 1 && !mineraldrop->at(m)->isMarkedForDeletion())
		{
			MineralDrop::playPickupSound();
			DropAmountEvent event;
			event.minerals = mineraldrop->at(m)->getMinerals();
			event.dispatch();
			Client::getInstance()->removeDrop(mineraldrop->at(m)->getDropId());
			mineraldrop->at(m)->markForDeletion();
		}
	}
}

void PlayerClient::regenerateHealth(double dt)
{
	bool playSound = false;
	if (!m_dead)
	{
		m_regenTimer += dt;
		if (m_regenTimer >= m_regenTimerThreshold)
		{
			//Start regenerating health
			if (m_currentHealth < m_maxHealth)
			{
				playSound = true;
				Client::getInstance()->addHealth(float(m_regenRate * dt));

				if (!m_regenHealthSound.isPlaying())
				{
					m_regenHealthSound.fadeIn(1.0);
					m_regenHealthSound.play();
				}
				m_regenHealthSound.setPitch(m_currentHealth / m_maxHealth);
			}
		}
	}
	if (!playSound)
	{
		m_regenHealthSound.pause();
	}
}

void PlayerClient::updatePowerupTimes(double dt)
{
	m_powerupTimeCluster -= dt;
	if (m_powerupTimeQuickPick >= 0)
	{
		m_powerupTimeQuickPick -= dt;
		if (m_powerupTimeQuickPick < 0)
			m_pickaxe.load("Pickaxe.fbx");
	}

	if (m_powerupTimeQuickGrapple >= 0.)
	{
		m_powerupTimeQuickGrapple -= dt;
		if (m_powerupTimeQuickGrapple < 0.)
			m_grapplingHook.setInfiniteRange(false);
	}

	if (m_powerupTimeEnemyOnScanner > 0.f) {
		m_powerupTimeEnemyOnScanner -= dt;
		if (m_powerupTimeEnemyOnScanner <= 0)
			SceneItem::getScene()->m_mc->setScannerPowerupState(false);
	}
}
