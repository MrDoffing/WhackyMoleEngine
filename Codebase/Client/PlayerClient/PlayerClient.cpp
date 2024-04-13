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
	GameObject(Identifier::GetClassID<PlayerClient>(), PhysicsType::Kinematic),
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
	m_dead = false;
	m_maxHealth = 100.0f;
	m_currentHealth = m_maxHealth;
	m_respawnCooldown = 5.0f;
	m_characterController = nullptr;

	m_mineralsPerVolumeUnit = MINERALS_PER_VOLUME_UNIT;

	setId();

	m_headlamp.setLightCookie(m_headlampLightCookie);

	m_takeDamageSound.setSound("squeak");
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
	if (!m_dead && Client::getInstance()->m_gameState != ClientGameState::spectateGame)
	{
		m_pickaxe.draw();
		m_headlamp.draw();
		if (m_explosionTool)
			m_explosionTool->draw();
		if (m_movementTool)
			m_movementTool->draw();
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
	if (Event_PowerupEffect::getEventID() == id)
	{
		const Event_PowerupEffect* data = static_cast<const Event_PowerupEffect*>(e);
		bool isLocalClient = (data->clientId == Client::getInstance()->getClientId());
		if (isLocalClient) {
			// Handle powerup effect
			PowerupType type = (PowerupType)data->type;
			bool isActivated = data->isActivated;
			m_powerupStates[data->type] = isActivated;
			switch (type)
			{
			case Cluster:
				if (isActivated) {
					// nothing
				}
				else {
					// nothing
				}
				break;
			case FastPick:
				m_pickaxe.setPowerupState(isActivated);
				break;
			case QuickGrapple:
				if (isActivated) {
					//m_grapplingHook.setInfiniteRange(true);
					//m_grapplingHook.setChangesToMax();
				}
				else {
					//m_grapplingHook.setInfiniteRange(false);
				}
				break;
			case EnemyOnScanner:
				if (isActivated) {
					SceneItem::getScene()->m_mc->setScannerPowerupState(true);
				}
				else {
					SceneItem::getScene()->m_mc->setScannerPowerupState(false);
				}
				break;
			}
		}
	}
	if (PlayerNearDepositStationEvent::getEventID() == id)
	{
		const PlayerNearDepositStationEvent* v = static_cast<const PlayerNearDepositStationEvent*>(e);
		m_depositEffect.setIfDepositing(v->depositing);
		m_depositEffect.setTarget(v->depositStationPosition + float3(0, 0.2f, 0));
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
	physx::PxShape** shapes = (physx::PxShape**)malloc(sizeof(physx::PxShape*) * numShapes);
	actor->getShapes(shapes, numShapes);

	physx::PxFilterData filterData;
	filterData.word2 = 1;
	for (unsigned int i = 0; i < numShapes; i++)
	{
		physx::PxShape* shape = shapes[i];
		shape->setSimulationFilterData(filterData);
	}
	free(shapes);
}

void PlayerClient::initialize()
{
	std::shared_ptr<GameObject> playerState = getScene()->createNetworkGameObject(Scene::NetworkClass::NOT_PlayerState);
	m_playerState = static_cast<PlayerState*>(playerState.get());
	m_playerState->initialize(Client::getInstance()->getClientId(), this);

	m_characterController = Physics::get()->createCharacterController(this, this);
	initPhysicsFilter();

	m_characterController->getActor()->userData = nullptr;
	m_characterController->getActor()->setName("Player");

	m_diggingParticles = SceneItem::getScene()->createGameObject<ParticleSystem>();
	m_diggingParticles->loadPreset("digging");

	m_depositEffect.link(getScene());
	m_depositEffect.init();

	m_pickaxe.init();

	PlayerLoadoutInfo& loadoutInfo = Client::getInstance()->getPlayerLoadoutInfo();
	m_explosionTool = CreateExplosionTool(loadoutInfo.m_explosionToolType);
	m_explosionTool->link(getScene());
	m_movementTool = CreateMovementTool(loadoutInfo.m_movementToolType, *this, *m_playerState);
	m_movementTool->link(getScene());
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
			horizontalMovement = Controls::getHorizontalMovementInput();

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
		if (/*!m_pickaxe.isAnimationPlaying()*/ m_pickaxeTimer > 0.1 && !m_dead)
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
		if (!m_dead) {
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

		// Update Explosion Tool
		if (m_explosionTool.get()) {
			m_explosionTool->setPosition(camera.getPosition());
			m_explosionTool->setRotation(camera.getRotation());

			if (!m_dead)
				m_explosionTool->updateInteraction(dt);
			m_explosionTool->update(dt);
		}
		// Update Movement Tool
		if (m_movementTool.get()) {
			m_movementTool->setPosition(camera.getPosition() + m_toolBobbingPosOffset);
			m_movementTool->setRotation(camera.getRotation());

			if (!m_dead)
				m_movementTool->updateInteraction(dt);
			m_movementTool->update(dt);

			// Handle animation for grapple
			if (m_movementTool->isMovementActive() && m_movementTool->getToolType() == MovementToolType::Grapple) {
				if (m_pickaxeTimer > 0.1 && m_currentAnimation != NetShared::AnimationEvent::AnimationType::Grapple && m_currentAnimation != NetShared::AnimationEvent::AnimationType::Dig)
				{
					changeAnimation(NetShared::AnimationEvent::AnimationType::Grapple, 1.0f);
				}
			}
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
		// Handle Explosion Tool on Death
		if (m_explosionTool.get())
			m_explosionTool->reset(); // reset on death
		m_knockbackFrictionTimer = 0.0f;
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
		}
	}

	// Pickaxe
	float3 pickaxeToolBobbingOffset = (m_pickaxe.getState() == Pickaxe::State::Idle ? m_toolBobbingPosOffset : float3(0.f)); // bob if idle
	m_pickaxe.setPosition(camera.getPosition() + pickaxeToolBobbingOffset);
	m_pickaxe.setRotation(camera.getRotation());
	m_pickaxe.update(dt);
	onPickaxeSwing();

	// HUD information
	checkForMineralDrop();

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

}

std::string PlayerClient::getName()
{
	return m_name;
}

GameObject* PlayerClient::getObject()
{
	return static_cast<GameObject*>(this);
}

float PlayerClient::getMaxHealth() const
{
	return m_maxHealth;
}

float PlayerClient::getHealth() const
{
	return Client::getInstance()->m_playerHealth;
}

int PlayerClient::getBagScore() const
{
	if (Client::getInstance()->m_gameState == ClientGameState::offline)
		return m_sandboxInventory;
	else
		return Client::getInstance()->m_playerScoreInventory;
}

int PlayerClient::getBankScore() const
{
	return Client::getInstance()->m_playerScoreBank;
}

bool PlayerClient::isAlive() const
{
	return !m_dead;
}

void PlayerClient::dealDamage(float damage, ClientID sourceID, NetShared::DamageType damageType, float3 knockback)
{
	Client::getInstance()->dealDamageToPlayer(Client::getInstance()->getClientId(), damage, sourceID, damageType, knockback);
	sendHealthFeedback();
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

bool PlayerClient::isAlive()
{
	return !m_dead;
}

float3 PlayerClient::getCenterPosition() const
{
	return getPosition() + float3(0, 0.33f / 2, 0);
}

void PlayerClient::hideTools(bool hide)
{
	//m_pickaxe.setVisibility(!hide);
	//m_grapplingHook.setVisibility(!hide);
}

void PlayerClient::respawn()
{
	Client::getInstance()->respawn(Client::getInstance()->getClientId());
	setPosition(m_respawnPoint);

	PlayerDeadEvent event;
	event.dead = false;
	event.timer = 0;
	event.dispatch();

	sendHealthFeedback();
	sendMineralsToHUD();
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
		Client::getInstance()->addScore(Client::getInstance()->getClientId(), nrOfMinerals);
	sendMineralsToHUD();
}

void PlayerClient::setId()
{
	m_playerId = Client::getInstance()->getClientId();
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
	bool hasControlOfMovement = ((m_movementTool.get() == nullptr || !m_movementTool->isMovementActive()) && m_knockbackFrictionTimer <= 0.0f); // player will slide if movement tool is active
	bool collidedWithGround = (flags & physx::PxControllerCollisionFlag::eCOLLISION_DOWN || flags & physx::PxControllerCollisionFlag::eCOLLISION_SIDES);

	if (collidedWithGround && flatGround && hasControlOfMovement)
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

physx::PxQueryHitType::Enum PlayerClient::preFilter(const physx::PxFilterData& filterData, const physx::PxShape* shape, const physx::PxRigidActor* actor, physx::PxHitFlags& queryFlags)
{
	physx::PxFilterData targetFilterData = shape->getQueryFilterData();
	if (filterData.word0 & targetFilterData.word0 ||
		filterData.word1 & targetFilterData.word1 ||
		filterData.word2 & targetFilterData.word2 ||
		filterData.word3 & targetFilterData.word3)
		return physx::PxQueryHitType::Enum::eTOUCH;
	else
		return physx::PxQueryHitType::Enum::eNONE;

	return physx::PxQueryHitType::Enum::eBLOCK; // Default
}

physx::PxQueryHitType::Enum PlayerClient::postFilter(const physx::PxFilterData& filterData, const physx::PxQueryHit& hit)
{
	physx::PxFilterData targetFilterData = hit.shape->getQueryFilterData();
	if (filterData.word0 & targetFilterData.word0 ||
		filterData.word1 & targetFilterData.word1 ||
		filterData.word2 & targetFilterData.word2 ||
		filterData.word3 & targetFilterData.word3)
		return physx::PxQueryHitType::Enum::eTOUCH;
	else
		return physx::PxQueryHitType::Enum::eNONE;

	return physx::PxQueryHitType::Enum::eBLOCK; // Default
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
			animation.playerId = Client::getInstance()->getClientId();
			animation.type = enumType;
			animation.animationSpeed = speed;
			Client::getInstance()->m_currentAnimation = animation;

		}
		else if (m_currentAnimation != 1)
		{
			m_currentAnimation = enumType;
			NetShared::AnimationEvent animation;
			animation.playerId = Client::getInstance()->getClientId();
			animation.type = enumType;
			animation.animationSpeed = speed;
			Client::getInstance()->m_currentAnimation = animation;

		}
		else if (m_currentAnimation == 1 && m_dead == false)
		{
			m_currentAnimation = enumType;
			NetShared::AnimationEvent animation;
			animation.playerId = Client::getInstance()->getClientId();
			animation.type = enumType;//NetShared::AnimationEvent::AnimationType::Sprint;
			animation.animationSpeed = speed;
			Client::getInstance()->m_currentAnimation = animation;
		}
	}
	if (m_currentAnimation == NetShared::AnimationEvent::AnimationType::Sprint && enumType == NetShared::AnimationEvent::AnimationType::Sprint)
	{
		m_currentAnimation = enumType;
		NetShared::AnimationEvent animation;
		animation.playerId = Client::getInstance()->getClientId();
		animation.type = enumType;
		animation.animationSpeed = speed;
		Client::getInstance()->m_currentAnimation = animation;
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

physx::PxRaycastBuffer PlayerClient::hitscanRay()
{
	physx::PxScene* scene = Physics::get()->getScene();

	Camera& camera = Graphics::getInstance()->getCamera(0);
	bool hit;

	physx::PxRaycastHit hitBuffer[50];
	physx::PxRaycastBuffer raycastHit(hitBuffer, 50);
	float3 pos = this->getPosition();
	float3 dir = camera.getForward();
	float offset = m_pickaxe.getStats().sweepOffset;
	float3 offsetPos = pos + (dir * offset);
	physx::PxVec3 startPos(physx::PxVec3(offsetPos.x, offsetPos.y, offsetPos.z));
	physx::PxVec3 direction(dir.x, dir.y, dir.z);
	float range = m_pickaxe.getStats().sweepRange;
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
	physx::PxSphereGeometry sweepSphere(m_pickaxe.getStats().sweepHitSphereRadius);
	float3 pos = this->getPosition();
	float3 dir = camera.getForward();
	float offset = m_pickaxe.getStats().sweepOffset;
	float3 offsetPos = pos + (dir * offset);
	physx::PxTransform startPos(physx::PxVec3(offsetPos.x, offsetPos.y, offsetPos.z));
	physx::PxVec3 direction(dir.x, dir.y, dir.z);
	float range = m_pickaxe.getStats().sweepRange;
	physx::PxQueryFilterData queryFilterData(physx::PxFilterData(0, FilterGroups::ALL, 0, 0), physx::PxQueryFlag::eDYNAMIC | physx::PxQueryFlag::eSTATIC | physx::PxQueryFlag::ePOSTFILTER | physx::PxQueryFlag::ePREFILTER);
	hit = scene->sweep(sweepSphere, startPos, direction, range, sweepHit, physx::PxHitFlag::eDEFAULT, queryFilterData, this);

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
	physx::PxQueryFilterData queryFilterData(physx::PxFilterData(0, FilterGroups::ALL, 0, 0), physx::PxQueryFlag::eDYNAMIC | physx::PxQueryFlag::eSTATIC | physx::PxQueryFlag::ePOSTFILTER | physx::PxQueryFlag::ePREFILTER);
	hit = scene->sweep(sweepSphere, startPos, direction, range, sweepHit, physx::PxHitFlag::eDEFAULT, queryFilterData, this);

	return sweepHit;
}

void PlayerClient::onPickaxeSwing()
{
	//Swing pickaxe
	bool shouldDig = (Controls::controlDown(Controls::DIG) && IO::get()->getMouseMode() == DirectX::Mouse::MODE_RELATIVE);
	m_pickaxe.setDigging(shouldDig);

	if (shouldDig && m_pickaxe.getState() == Pickaxe::State::Digging)
	{
		if (m_currentAnimation != NetShared::AnimationEvent::AnimationType::Dig)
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
	}

	if (m_pickaxe.checkAttack())
	{
		//Do a raycast to identify if minerals was hit
		if (!raycastForHitables())
		{
			pickaxeDestroyTerrain();
		}

		//Do a sweep for enemy hit detection
		sweepForEnemyPlayers();

		// damage worms
		damageRayWorms();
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
	const MeleeWeaponSettings& pickaxeParams = m_pickaxe.getStats();
	const float maxRayDist = pickaxeParams.hitRange;
	const float destructionRadius = 0.4f;

	// raycast variables
	const float3 rayPoint = camera.getPosition();
	const float3 rayDirection = camera.getForward();
	float rayDistance = maxRayDist;
	float3 intersectionPoint, intersectionNormal;

	// Closest ray cast variables
	int closestType = 0;
	float closestDistance = -1;

	// raycast borders
	const std::vector<std::shared_ptr<ImpenetrableBox>>& borders = *scene->getGameObjects<ImpenetrableBox>();
	for (size_t i = 0; i < borders.size(); i++)
	{
		if (borders[i]->raycast(rayPoint, rayDirection, rayDistance, intersectionPoint, intersectionNormal))
		{
			if (closestDistance == -1 || rayDistance < closestDistance)
			{
				closestDistance = rayDistance;
				closestType = 2;
			}
		}
	}

	// If player is hitting the terrain
	if (scene->m_mc->raycast(rayPoint, rayDirection, rayDistance, intersectionPoint, intersectionNormal))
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

		float3 sampledColor = getScene()->m_mc->sampleTerrainColor(intersectionPoint);
		float3 terrainHSV = rgb2hsv(sampledColor);
		if (m_diggingParticles->getCacheCount() > 0) {
			std::vector<float3>& particleColors = m_diggingParticles->getCache(0)->getDescription().colors;
			particleColors.clear();
			particleColors.push_back(hsv2rgb(terrainHSV * float3(1, 1, 1)));
			particleColors.push_back(hsv2rgb(terrainHSV * float3(1, 1, 1.2f)));
			particleColors.push_back(hsv2rgb(terrainHSV * float3(1, 1, 0.8f)));
		}
		m_diggingParticles->setPosition(intersectionPoint);
		m_diggingParticles->burst();

		//GamePad vibration
		GP::getInstance()->startDigVibration();

		// Destroy the terrain
		std::array<float, (UINT8)VoxelSubType::LENGTH> destruction;
		scene->m_mc->damageSphere(intersectionPoint, destructionRadius, 0.5f, destruction);
		float3 voxelSize = scene->m_mc->getVoxelSize();
		float voxelVolume = voxelSize.x * voxelSize.y * voxelSize.z;
		float mineralVolumeDestruction = voxelVolume * destruction[(UINT8)VoxelSubType::Mineral] / 255.f;
		m_mineralCollection += mineralVolumeDestruction * m_mineralsPerVolumeUnit;
		int mineralValue = (int)floor(m_mineralCollection);
		if (mineralValue != 0) {
			m_mineralCollection -= mineralValue;
			addMinerals(mineralValue);
			DropAmountEvent event;
			event.minerals = mineralValue;
			event.dispatch();
		}
		Client::getInstance()->syncTerrainDestruction(intersectionPoint, destructionRadius, NetShared::TerrainDestructionCause::Pickaxe);
		break;
	}
	case 2: // border
	{
		float pitch = RandomFloat(0.8f, 1.0f);
		ac->quickPlay3D("metal_hit", intersectionPoint, 1.0f, pitch);
		break;
	}
	default:
		break;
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

			Client::getInstance()->sendLobbyMessage(ClientToServer::LobbyMessage::DamagePowerupBox, box);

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
			int decorId = -1;

			//Client::getInstance()->m_tcpPacket << ClientToServer::packageType::DamageDecor;
			//Client::getInstance()->m_tcpPacket << decorId;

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
						// Deal damage
						float pickaxeDamage = m_pickaxe.getStats().damage;
						float3 knockback = tempEnemy->getPosition() - this->getPosition();
						knockback.Normalize();
						tempEnemy->dealDamage(pickaxeDamage, Client::getInstance()->getClientId(), NetShared::DamageType::Pickaxe, knockback * m_pickaxeKnockBackStrength);
						tempEnemy->setHit(true);
						// Dispatch hitmarker event
						RenderHitMarkerEvent event;
						event.weapontype = NetShared::DamageType::Pickaxe;
						event.dispatch();
						// Play hit sound
						AudioController::getInstance()->quickPlay("hitmarker_pickaxe");

						break;
					}
					else if (temp->getClassID() == Identifier::GetClassID<BotPlayer>())
					{
						BotPlayer* tempBot = (BotPlayer*)actor->userData;
						// Deal damage
						float pickaxeDamage = m_pickaxe.getStats().damage;
						float3 knockback = tempBot->getBodyPosition() - this->getPosition();
						knockback.Normalize();
						tempBot->dealDamage(pickaxeDamage, Client::getInstance()->getClientId(), NetShared::DamageType::Pickaxe, knockback * m_pickaxeKnockBackStrength);
						// Dispatch hitmarker event
						RenderHitMarkerEvent event;
						event.dispatch();
						// Play hit sound
						AudioController::getInstance()->quickPlay("hitmarker_pickaxe");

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
			SoundID enemyHitSound = ac->createSound("hitmarker_pickaxe");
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
		float distance = m_pickaxe.getStats().hitRange; // pickaxe range
		float3 iPos, iNorm;
		worms[i]->damageRay(pos, dir, distance, iPos, iNorm, m_pickaxe.getStats().damage, Client::getInstance()->getClientId());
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

	if (score > 0)
	{
		Client::getInstance()->createDrop(Client::getInstance()->getClientId(), pos, Client::getInstance()->m_playerScoreInventory / 2);
		Client::getInstance()->addScore(Client::getInstance()->getClientId(), -Client::getInstance()->m_playerScoreInventory / 2); // remove bag score
	}
}

void PlayerClient::checkForMineralDrop()
{
	Scene* scene = SceneItem::getScene();
	const std::vector<std::shared_ptr<MineralDrop>>* mineraldrop = scene->getGameObjects<MineralDrop>();
	for (int m = 0; m < mineraldrop->size(); m++)
	{
		float distanceToDrop = float3::Distance(mineraldrop->at(m)->getPosition(), this->getPosition());
		if (distanceToDrop <= 1 && !mineraldrop->at(m)->isMarkedForDeletion())
		{
			MineralDrop::playPickupSound();
			DropAmountEvent event;
			event.minerals = mineraldrop->at(m)->getMinerals();
			event.dispatch();
			Client::getInstance()->removeDrop(Client::getInstance()->getClientId(), mineraldrop->at(m)->getDropId());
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
				HealingEvent event;
				event.healthPercentage = m_currentHealth / m_maxHealth;
				event.dispatch();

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
		m_regenHealthSound.stop();
	}
}
