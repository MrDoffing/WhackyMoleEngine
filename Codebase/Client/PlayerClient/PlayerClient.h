#pragma once
#include "DrawableMesh.h"
#include "Camera.h"

class PlayerClient : public DrawableMesh
{
private:
	std::string m_name;
	float m_health;
	int m_minerals;

	physx::PxController* m_characterController;
	bool m_onGround;
public: 
	PlayerClient();
	~PlayerClient();

	void update(double dt);
	std::string getName();
	float getHealth();
	int getMinerals();
	bool isOnGround();

	void setName(std::string name);
	void setHealth(float health);
	void addHealth(float health);
	void setMinerals(int nrOfMinerals);
	void addMinerals(int nrOfMinerals);

	void setCharacterController(physx::PxController* controller);
	void move(float3 dir, float dt, physx::PxControllerFilters filter = physx::PxControllerFilters());
	void setPosition(float3 position) override;

	bool hitscanSphere(physx::PxScene* scene, Camera& cam);
};