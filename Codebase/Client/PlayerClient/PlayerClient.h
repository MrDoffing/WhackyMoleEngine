#pragma once
#include "DrawableMesh.h"

class PlayerClient : public DrawableMesh
{
private:
	std::string m_name;
	bool m_alive;

	float m_maxHealth;
	float m_currentHealth;

	int m_minerals;

	physx::PxController* m_characterController;
	bool m_onGround;

	void sendHealthToHUD();
	void sendMineralsToHUD();
public: 
	PlayerClient();
	~PlayerClient();

	void update(double dt);
	std::string getName();
	float getCurrentHealth() const;
	float getMaxHealth() const;
	int getMinerals();
	bool isOnGround();
	bool isAlive();

	void respawn(float3 position);

	void setName(std::string name);
	void setHealth(float maxHealth);
	void addHealth(float health);
	void takeDamage(float damage);
	void setMinerals(int nrOfMinerals);
	void addMinerals(int nrOfMinerals);

	void setCharacterController(physx::PxController* controller);
	void move(float3 dir, float dt, physx::PxControllerFilters filter = physx::PxControllerFilters());
	void setPosition(float3 position) override;
};