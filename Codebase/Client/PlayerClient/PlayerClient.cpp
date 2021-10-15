#include "pch.h"
#include "Events.h"
#include "PlayerClient.h"
#include "Graphics.h"

void PlayerClient::_draw(const float4x4& matrix)
{
	m_pickaxe.draw();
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
	m_currentHealth = 100.0f;
	m_minerals = 0;
	m_characterController = nullptr;

	m_pickaxe.setTransform(this->getPosition(), this->getRotation(), this->getScale());
	setId();
}

PlayerClient::~PlayerClient()
{
}

void PlayerClient::update(double dt)
{
	m_pickaxe.setPosition(this->getPosition());
	m_pickaxe.update(dt);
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

bool PlayerClient::isOnGround()
{
	return m_onGround;
}

bool PlayerClient::isAlive()
{
	return m_alive;
}

void PlayerClient::respawn()
{
	m_currentHealth = m_maxHealth;
	m_minerals = 0;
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

		// For now we respawn the player immediately,
		// this can be changed later by checking if isAlive() and then respawn.
		respawn();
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

void PlayerClient::setCharacterController(physx::PxController* controller)
{
	m_characterController = controller;
	m_characterController->getActor()->setName("Player");
	m_characterController->getActor()->userData = (void*)m_playerId;
	

}

void PlayerClient::move(float3 dir, float dt, physx::PxControllerFilters filter)
{
	physx::PxVec3 disp(dir.x, dir.y, dir.z);
	
	const physx::PxU32 flags = m_characterController->move(disp, 0.0001f, dt, filter);	// filter properties is right now set to NULL. elapsedTime doesn't seem to do anything

	// ex. check landing
	if (flags & physx::PxControllerCollisionFlag::eCOLLISION_DOWN)
	{
		m_onGround = true;
	}
	else
	{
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

physx::PxSweepBuffer PlayerClient::hitscanSphere(physx::PxScene* scene)
{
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

physx::PxSweepBuffer PlayerClient::hitscanSphere(physx::PxScene* scene, float radius, float offset, float range)
{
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

void PlayerClient::startPickaxeAnimation(bool start)
{
	m_pickaxe.startAnimation(start);
}
