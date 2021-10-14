#pragma once
#include "DrawableMesh.h"
#include "Client.h"
#include "Pickaxe.h"


class PlayerClient : public DrawableMesh
{
private:
	std::string m_name;
	int m_playerId;
	float m_health;
	int m_minerals;

	Pickaxe m_pickaxe;


	physx::PxController* m_characterController;
	bool m_onGround;
	void _draw(const float4x4& matrix) override;
public: 
	PlayerClient();
	~PlayerClient();

	void update(double dt);
	std::string getName();
	float getHealth();
	int getMinerals();
	int getId();
	bool isOnGround();

	void setName(std::string name = Client::getInstance()->getName());
	void setHealth(float health);
	void addHealth(float health);
	void setMinerals(int nrOfMinerals);
	void addMinerals(int nrOfMinerals);
	void setId();

	void setCharacterController(physx::PxController* controller);
	void move(float3 dir,float dt, physx::PxControllerFilters filter = physx::PxControllerFilters());
	void setPosition(float3 position) override;

	physx::PxSweepBuffer hitscanSphere(physx::PxScene* scene);
	void startPickaxeAnimation(bool start);
	
};