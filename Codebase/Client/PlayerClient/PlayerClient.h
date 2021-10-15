#pragma once
#include "DrawableMesh.h"
#include "Client.h"
#include "Pickaxe.h"


class PlayerClient : public DrawableMesh
{
private:
	std::string m_name;
	bool m_alive;

	float m_maxHealth;
	float m_currentHealth;

	int m_playerId;
	float m_health;
	int m_minerals;

	Pickaxe m_pickaxe;


	physx::PxController* m_characterController;
	bool m_onGround;

	void sendHealthToHUD();
	void sendMineralsToHUD();
	void _draw(const float4x4& matrix) override;
public: 
	PlayerClient();
	~PlayerClient();

	void update(double dt);
	std::string getName();
	float getCurrentHealth() const;
	float getMaxHealth() const;
	int getMinerals();
	int getId();
	bool isOnGround();
	bool isAlive();

	void respawn();

	void setName(std::string name = Client::getInstance()->getName());
	void setHealth(float maxHealth);
	void addHealth(float health);
	void takeDamage(float damage);
	void setMinerals(int nrOfMinerals);
	void addMinerals(int nrOfMinerals);
	void setId();

	void setCharacterController(physx::PxController* controller);
	void move(float3 dir,float dt, physx::PxControllerFilters filter = physx::PxControllerFilters());
	void setPosition(float3 position) override;

	physx::PxSweepBuffer hitscanSphere(physx::PxScene* scene);
	physx::PxSweepBuffer hitscanSphere(physx::PxScene* scene, float radius, float offset, float range);
	void startPickaxeAnimation(bool start);
	
};