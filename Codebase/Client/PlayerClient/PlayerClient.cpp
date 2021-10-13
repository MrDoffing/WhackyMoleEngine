#include "pch.h"
#include "PlayerClient.h"
#include "Graphics.h"

void PlayerClient::_draw(const float4x4& matrix)
{
	m_pickaxe.draw();
}

PlayerClient::PlayerClient()
{
	m_onGround = false;
	m_health = 0;
	m_minerals = 0;
	m_characterController = nullptr;

	m_pickaxe.setTransform(this->getPosition(), this->getRotation(), this->getScale());
	m_pickaxeSettings.hitSphereRadius = 0.2f;
	m_pickaxeSettings.offset = 0.5f;
	m_pickaxeSettings.range = 1.0f;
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

float PlayerClient::getHealth()
{
	return m_health;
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
	physx::PxSphereGeometry sweepSphere(m_pickaxeSettings.hitSphereRadius);
	float3 pos = this->getPosition();
	float3 dir = camera.getForward();
	float offset = m_pickaxeSettings.offset;
	float3 offsetPos = pos + (dir * offset);
	physx::PxTransform startPos(physx::PxVec3(offsetPos.x, offsetPos.y, offsetPos.z));
	physx::PxVec3 direction(dir.x, dir.y, dir.z);
	float range = m_pickaxeSettings.range;
	hit = scene->sweep(sweepSphere, startPos, direction, range, sweepHit);
	
	return sweepHit;
}

void PlayerClient::setPickaxeSettings(float hitSphereRadius, float offset, float range)
{
	m_pickaxeSettings.hitSphereRadius = hitSphereRadius;
	m_pickaxeSettings.offset = offset;
	m_pickaxeSettings.range = range;
}

void PlayerClient::setPickaxeRadius(float hitSphereRadius)
{
	m_pickaxeSettings.hitSphereRadius = hitSphereRadius;
}

void PlayerClient::setPickaxeoffset(float offset)
{
	m_pickaxeSettings.offset = offset;
}

void PlayerClient::setPickaxeRange(float range)
{
	m_pickaxeSettings.range = range;
}

void PlayerClient::startPickaxeAnimation(bool start)
{
	m_pickaxe.startAnimation(start);
}
