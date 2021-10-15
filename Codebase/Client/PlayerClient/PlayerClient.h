#pragma once
#include "DrawableMesh.h"

class PlayerClient : public DrawableMesh, public physx::PxUserControllerHitReport, public physx::PxControllerBehaviorCallback
{
private:
	std::string m_name;
	float m_health;
	int m_minerals;

	float m_rotationSpeed = 0.0025f;
	const float m_movementSpeed = 2.f; // speed of the player (units/seconds)
	const float m_desiredSpeedInAir = m_movementSpeed; // speed in air is the same as movement speed
	const float m_inAirAcceleration = 0.00001f; // how quickly the player reaches max velocity (0 = instantly, 1 = never)
	const float m_slopeLimit = 0.4; // slope angle when it is too steep (0 = wall, 1 = floor)
	float3 m_velocity;

	float m_jumpMaxTime = 0.25f; // how long in seconds after the player leaves the ground that he can still jump
	float m_jumpTimer = m_jumpMaxTime; // countdown timer for the jump

	bool m_collisionsOnMove = false; // any collisions in controller::move 
	float3 m_latestCollisionNormal; // latest collision normal in controller::move 

	const int m_linkedCameraIndex = 0;

	physx::PxController* m_characterController;
	bool m_onGround; // is the player touching the ground
public:
	PlayerClient();
	~PlayerClient();

	std::string getName();
	float getHealth();
	int getMinerals();
	float3 getVelocity() const;
	bool isOnGround();

	void setName(std::string name);
	void setHealth(float health);
	void addHealth(float health);
	void setMinerals(int nrOfMinerals);
	void addMinerals(int nrOfMinerals);

	void update(double dt);
	void applyForce(float3 force);
	void setForce(float3 force);

	void setCharacterController(physx::PxController* controller);
	void move(float3 dir, float dt, physx::PxControllerFilters filter = physx::PxControllerFilters());
	void setPosition(float3 position) override;

	void onShapeHit(const physx::PxControllerShapeHit& hit) override;
	void onControllerHit(const physx::PxControllersHit& hit) override;
	void onObstacleHit(const physx::PxControllerObstacleHit& hit) override;

	physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxShape& shape, const physx::PxActor& actor) override;
	physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxController& controller) override;
	physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxObstacle& obstacle) override;
};