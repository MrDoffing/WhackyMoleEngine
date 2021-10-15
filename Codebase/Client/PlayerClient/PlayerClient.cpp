#include "pch.h"
#include "PlayerClient.h"
#include "IOHandler.h"
#include "Graphics.h"

PlayerClient::PlayerClient()
{
	m_onGround = false;
	m_health = 0;
	m_minerals = 0;
	m_characterController = nullptr;
}

PlayerClient::~PlayerClient()
{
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

		float3 forward = camera.getForward();
		forward.y = 0;
		forward.Normalize();
		float3 right = camera.getRight();

		if (isOnGround()) {
			// horizontal movement
			m_velocity += forward * movement.z * m_movementSpeed +
				right * movement.x * m_movementSpeed;

			// jumping
			m_velocity.y = Clamp<float>(movement.y, 0, 1) * 4.f;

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
			if (m_jumpTimer > 0 && movement.y > 0) {
				m_velocity.y = 4.f;
				m_jumpTimer = 0; // nullify jump timer after jump
			}
			m_jumpTimer = Clamp<float>(m_jumpTimer - dt, 0, 1); // reduce jump timer when in air

			// apply velocity to movement
			float gravity = 9.82f;
			m_velocity.y -= gravity * (float)dt;

		}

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
		camera.setRotation(rotation);
	}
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

float PlayerClient::getHealth()
{
	return m_health;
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

void PlayerClient::setName(std::string name)
{
	m_name = name;
}

void PlayerClient::setHealth(float health)
{
	m_health = health;
}

void PlayerClient::addHealth(float health)
{
	m_health += health;
}

void PlayerClient::setMinerals(int nrOfMinerals)
{
	m_minerals = nrOfMinerals;
}

void PlayerClient::addMinerals(int nrOfMinerals)
{
	m_minerals += nrOfMinerals;
}

void PlayerClient::setCharacterController(physx::PxController* controller)
{
	m_characterController = controller;
}

void PlayerClient::move(float3 dir, float dt, physx::PxControllerFilters filter)
{
	physx::PxVec3 disp(dir.x, dir.y, dir.z);

	m_collisionsOnMove = false; // reset
	const physx::PxU32 flags = m_characterController->move(disp, 0.0001f, dt, filter);	// filter properties is right now set to NULL. elapsedTime doesn't seem to do anything

	// Check landing
	bool flatGround = m_latestCollisionNormal.Dot(float3(0, 1, 0)) > m_slopeLimit; // is on flat ground
	if ((flags & physx::PxControllerCollisionFlag::eCOLLISION_DOWN) && flatGround)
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
