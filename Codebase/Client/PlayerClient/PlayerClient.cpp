#include "pch.h"
#include "Events.h"
#include "PlayerClient.h"
#include "IOHandler.h"
#include "Graphics.h"
#include "Controls.h"

void PlayerClient::_draw(const float4x4& matrix)
{
	m_pickaxe.draw();

	m_grapplingHook.draw();
}

// Whenever player health gets changed we have to send out that information 
void PlayerClient::sendHealthToHUD()
{
	DelegatePlayerHealthEvent event;
	event.currentHealth = m_currentHealth;
	event.maxHealth = m_maxHealth;
	event.dispatch();
}

// Whenever player minerals gets changed we have to send out that information 
void PlayerClient::sendMineralsToHUD()
{
	DelegatePlayerInventoryEvent event;
	event.mineralAmount = m_minerals;
	event.dispatch();
}

PlayerClient::PlayerClient()
{
	m_onGround = false;
	m_alive = true;
	m_maxHealth = 100.0f;
	m_currentHealth = m_maxHealth;
	m_minerals = 0; // For testing purposes
	m_characterController = nullptr;

	m_pickaxe.setTransform(this->getPosition(), this->getRotation(), this->getScale());
	setId();
}

PlayerClient::~PlayerClient()
{
}

void PlayerClient::initialize()
{
	m_characterController = Physics::get()->createCharacterController(this, this);

	m_grapplingHook.link(SceneItem::getScene());
}

void PlayerClient::update(double dt)
{
	if (Graphics::getInstance()->getActiveCameraIndex() == m_linkedCameraIndex) {
		IO* io = IO::get();
		Camera& camera = Graphics::getInstance()->getCamera(m_linkedCameraIndex);

		float3 movement = float3(
			float(io->keyDown(DirectX::Keyboard::D) - io->keyDown(DirectX::Keyboard::A)),
			float(io->keyDown(DirectX::Keyboard::Space) - io->keyDown(DirectX::Keyboard::LeftShift)),
			float(io->keyDown(DirectX::Keyboard::W) - io->keyDown(DirectX::Keyboard::S)));
		float3 horizontalMovement = float3(movement.x, 0, movement.z);
		horizontalMovement.Normalize();
		bool jump = movement.y > 0;

		float3 forward = camera.getForward();
		forward.y = 0;
		forward.Normalize();
		float3 right = camera.getRight();

		if (isOnGround()) {
			// horizontal movement
			m_velocity += forward * horizontalMovement.z * m_movementSpeed +
				right * horizontalMovement.x * m_movementSpeed;

			// jumping
			if (jump)
				m_velocity.y = m_jumpForce;

			m_jumpTimer = m_jumpMaxTime; // reset jump timer
		}
		else {
			// in air
			// horizontal movement
			float3 desiredVelocity = forward * movement.z + right * movement.x;
			desiredVelocity.Normalize();
			float3 desiredDirection = desiredVelocity;
			desiredVelocity *= m_desiredSpeedInAir;

			if (desiredVelocity.Length() > 0) {
				float speedInDir = m_velocity.Dot(desiredDirection);
				float3 flatVelocity = m_velocity - speedInDir * desiredDirection;
				if (speedInDir < m_desiredSpeedInAir) {
					float speedDiff = m_desiredSpeedInAir - speedInDir;
					float newSpeed = speedInDir + speedDiff * (1 - pow(m_inAirAcceleration, dt));
					m_velocity = flatVelocity + newSpeed * desiredDirection;
				}
			}

			// jumping
			if (m_jumpTimer > 0 && jump) {
				m_jumpTimer = 0; // nullify jump timer after jump
				m_velocity.y = m_jumpForce;
			}
			m_jumpTimer = Clamp<float>(m_jumpTimer - dt, 0, 1); // reduce jump timer when in air

			// Hook Dash
			bool hookGrabbed = m_grapplingHook.getHookState() == GrapplingHook::HookState::Hook_Grabbed;
			if (hookGrabbed && jump) {
				m_grapplingHook.retractHook();
				float3 jumpDirection = forward * horizontalMovement.z + right * horizontalMovement.x + float3(0, 1, 0) * 1.f;
				jumpDirection.Normalize();
				float currForceInJumpDir = m_velocity.Dot(jumpDirection);
				// dash if current force isnt greater than dash force
				if (currForceInJumpDir < m_dashForce) {
					m_velocity -= jumpDirection * currForceInJumpDir; // remove current force in direction
					m_velocity += jumpDirection * m_dashForce; // add force in direction (dash)
				}
			}

			// apply gravity
			float gravity = 9.82f;
			m_velocity.y -= gravity * (float)dt;

		}

		// apply velocity to movement
		move(m_velocity * (float)dt, dt);
		camera.setPosition(getPosition());

		if (isOnGround()) {
			m_velocity.x = 0;
			m_velocity.z = 0;
		}

		// Rotation (delta time should not be applied here)
		DirectX::XMINT2 mouseMovement = io->getMouseMovement();
		float3 rotation = camera.getRotation();
		rotation.y += (mouseMovement.x * m_rotationSpeed);
		rotation.x += (mouseMovement.y * m_rotationSpeed);
		rotation.x = Clamp(rotation.x, 0.999f * -DirectX::XM_PI / 2, 0.999f * DirectX::XM_PI / 2);
		setRotation(rotation);
		camera.setRotation(rotation);
	}
	m_pickaxe.setPosition(this->getPosition());
	m_pickaxe.update(dt);

	// Grappling Hook
	m_grapplingHook.setPosition(getPosition());
	m_grapplingHook.setRotation(getRotation());
	if (Controls::getInstance()->controlDown(Controls::ControlFunction::GRAPPLE))
		m_grapplingHook.activate(); // use grappling hook
	m_grapplingHook.update(dt);
}

void PlayerClient::applyForce(float3 force)
{
	m_velocity += force;
}

void PlayerClient::setForce(float3 force)
{
	m_velocity = force;
}

std::string PlayerClient::getName()
{
	return m_name;
}

float PlayerClient::getCurrentHealth() const
{
	return m_currentHealth;
}

float PlayerClient::getMaxHealth() const
{
	return m_maxHealth;
}

int PlayerClient::getId()
{
	return m_playerId;
}

int PlayerClient::getMinerals()
{
	return m_minerals;
}

float3 PlayerClient::getVelocity() const
{
	return m_velocity;
}

bool PlayerClient::isOnGround()
{
	return m_onGround;
}

bool PlayerClient::isAlive()
{
	return m_alive;
}

void PlayerClient::respawn(float3 position)
{
	m_currentHealth = m_maxHealth;
	m_minerals = 0;
	setPosition(position);
	m_alive = true;

	sendHealthToHUD();
	sendMineralsToHUD();
}

void PlayerClient::takeDamage(float damage)
{
	m_currentHealth = m_currentHealth - damage;
	if (m_currentHealth < 0.0f)
	{
		m_currentHealth = 0.0f;
		m_alive = false;
	}
	sendHealthToHUD();
}

void PlayerClient::setName(std::string name)
{
	m_name = name;
}

void PlayerClient::setHealth(float maxHealth)
{
	m_maxHealth = maxHealth;
	sendHealthToHUD();
}

void PlayerClient::addHealth(float health)
{
	m_currentHealth += health;
	if (m_currentHealth > m_maxHealth)
	{
		m_currentHealth = m_maxHealth;
	}

	sendHealthToHUD();
}

void PlayerClient::setMinerals(int nrOfMinerals)
{
	m_minerals = nrOfMinerals;
	sendMineralsToHUD();
}

void PlayerClient::addMinerals(int nrOfMinerals)
{
	m_minerals = m_minerals + nrOfMinerals;
	sendMineralsToHUD();
}

void PlayerClient::setId()
{
	m_playerId = Client::getInstance()->getId();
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
		m_onGround = true;
	else
		m_onGround = false;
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
	//ErrorLogger::log("OnShapeHit");

	// remove velocity force against normal
	float3 normal = float3(hit.worldNormal.x, hit.worldNormal.y, hit.worldNormal.z);
	m_velocity -= normal * m_velocity.Dot(normal);

	// store information on collision
	m_collisionsOnMove = true; // collided in move
	m_latestCollisionNormal = normal;
}

void PlayerClient::onControllerHit(const physx::PxControllersHit& hit)
{
	ErrorLogger::log("ControllerHit");
}

void PlayerClient::onObstacleHit(const physx::PxControllerObstacleHit& hit)
{
	ErrorLogger::log("ObstacleHit");
}

physx::PxControllerBehaviorFlags PlayerClient::getBehaviorFlags(const physx::PxShape& shape, const physx::PxActor& actor)
{
	//ErrorLogger::log("Flag Shape Actor");
	return physx::PxControllerBehaviorFlags();
}

physx::PxControllerBehaviorFlags PlayerClient::getBehaviorFlags(const physx::PxController& controller)
{
	//ErrorLogger::log("Flag Controller");
	return physx::PxControllerBehaviorFlags();
}

physx::PxControllerBehaviorFlags PlayerClient::getBehaviorFlags(const physx::PxObstacle& obstacle)
{
	//ErrorLogger::log("Flag Obstacle");
	return physx::PxControllerBehaviorFlags();
}

physx::PxSweepBuffer PlayerClient::hitscanSphere()
{
	physx::PxScene* scene = Physics::get()->getScene();

	Camera& camera = Graphics::getInstance()->getCamera(0);
	bool hit;

	physx::PxSweepBuffer sweepHit;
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

void PlayerClient::startPickaxeAnimation(bool start)
{
	m_pickaxe.startAnimation(start);
}
