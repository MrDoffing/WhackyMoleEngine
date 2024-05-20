#pragma once

class CharacterController {
private:
	float3 m_velocity;

public:
	virtual float3 getVelocity() const;
	virtual void setVelocity(float3 velocity);
	virtual void addForce(float3 force);
};