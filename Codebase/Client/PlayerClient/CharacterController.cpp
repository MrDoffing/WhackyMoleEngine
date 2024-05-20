#include "pch.h"
#include "CharacterController.h"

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
