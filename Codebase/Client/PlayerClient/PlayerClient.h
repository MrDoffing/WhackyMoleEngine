#pragma once
#include "DrawableMesh.h"
#include "Client.h"

struct meleeWeaponSetting
{
	float hitSphereRadius;
	float3 offset;
	float range;
};
class PlayerClient : public DrawableMesh
{
private:
	std::string m_name;
	int m_playerId;
	float m_health;
	int m_minerals;

	meleeWeaponSetting m_pickaxe;

	physx::PxController* m_characterController;
	bool m_onGround;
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

	physx::PxSweepBuffer hitscanSphere(physx::PxScene* scene, float3 forward);

	//Utility functions for weapon settings with default values
	void setPickaxeSettings(float hitSphereRadius = 0.2f, float3 offset = float3(0.0f, 0.0f, 0.5f), float range = 1.0f);
	void setPickaxeRadius(float hitSphereRadius = 0.2f);
	void setPickaxeoffset(float3 offset = float3(0.0f, 0.0f, 0.5f));
	void setPickaxeRange(float range = 1.0f);

};