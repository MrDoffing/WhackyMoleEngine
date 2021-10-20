#pragma once
#include "DrawableMesh.h"
#include "Client.h"
#include "Pickaxe.h"
#include "Physics.h"
#include "SceneItem.h"




class PlayerClient : public DrawableMesh, public physx::PxUserControllerHitReport, public physx::PxControllerBehaviorCallback, public SceneItem
{
private:
	//Debug for sweep
	float3 debugPos;
	bool debugPlay = false;
	float3 dir;
	float delta;
	//--------------------------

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

	void initialize();
	void update(double dt);
	std::string getName();
	float getCurrentHealth() const;
	float getMaxHealth() const;
	int getMinerals();
	int getId();
	bool isOnGround();
	bool isAlive();

	void respawn(float3 position);

	void setName(std::string name = Client::getInstance()->getName());
	void setHealth(float maxHealth);
	void addHealth(float health);
	void takeDamage(float damage);
	void setMinerals(int nrOfMinerals);
	void addMinerals(int nrOfMinerals);
	void setId();

	void move(float3 dir, float dt, physx::PxControllerFilters filter = physx::PxControllerFilters());
	void setPosition(float3 position) override;

	void onShapeHit(const physx::PxControllerShapeHit& hit) override;
	void onControllerHit(const physx::PxControllersHit& hit) override;
	void onObstacleHit(const physx::PxControllerObstacleHit& hit) override;

	physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxShape& shape, const physx::PxActor& actor) override;
	physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxController& controller) override;
	physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxObstacle& obstacle) override;

	physx::PxRaycastBuffer hitscanRay();
	physx::PxSweepBuffer hitscanSphere();
	physx::PxSweepBuffer hitscanSphere( float radius, float offset, float range);
	void startPickaxeAnimation(bool start);

	void onPickaxeSwing();
	void destroyTerrain();
	void scanForMinerals();
	
};
