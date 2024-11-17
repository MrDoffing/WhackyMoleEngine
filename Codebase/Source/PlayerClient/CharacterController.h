#pragma once
#include "GameObject.h"

class CharacterController {
private:
	float3 m_velocity;
	GameObject& m_gameobject;

public:
	GameObject& getObject() const;
	virtual float3 getVelocity() const;
	virtual void setVelocity(float3 velocity);
	virtual void addForce(float3 force);
	virtual bool isJumping() const { return false; }

	CharacterController(GameObject& gameobject);
};