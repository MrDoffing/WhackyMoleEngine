#include "pch.h"
#include "CharacterController.h"
#include "GameObject.h"

GameObject& CharacterController::getObject() const
{
	return m_gameobject;
}

float3 CharacterController::getVelocity() const
{
	return m_velocity;
}

void CharacterController::setVelocity(float3 velocity)
{
	m_velocity = velocity;
}

void CharacterController::addForce(float3 force)
{
	m_velocity += force;
}

CharacterController::CharacterController(GameObject& gameobject) : 
	m_gameobject(gameobject)
{
}
