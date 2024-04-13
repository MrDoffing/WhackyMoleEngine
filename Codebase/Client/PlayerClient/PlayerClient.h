#pragma once
#include "GameObject.h"
#include "IPlayer.h"
#include "DrawableMesh.h"
#include "Client.h"
#include "Physics.h"
#include "GrapplingHook.h"
#include "SceneItem.h"
#include "Spotlight.h"
#include "ParticleSystem.h"
#include "EventListener.h"
#include "Powerup.h"
#include "MineralDepositEffect.h"
#include "Pickaxe.h"
#include "CharacterController.h"
#include "ExplosionTool.h"
#include "MovementTool.h"
#include "PlayerState.h"

class PlayerClient : public GameObject, public IPlayer, public CharacterController, public physx::PxUserControllerHitReport, public physx::PxControllerBehaviorCallback, public EventListener, physx::PxQueryFilterCallback
{
private:
	// Player information
	PlayerState* m_playerState = nullptr;
	std::string m_name;
	ClientID m_playerId = CLIENT_ID_NULL;
	int m_minerals;
	float m_maxHealth;
	float m_currentHealth;
	int m_tempSaveMineralValue = 0; // Used for saving the amount of minerals in inventory for deathevent to be printed in UI

	bool m_isPickingUpPowerups = true;

	// Offline/Sandbox variables
	int m_sandboxInventory = 0;

	// Player states
	bool m_dead;
	bool m_respawned;
	float m_respawnCooldown;
	float3 m_respawnPoint;

	NetShared::AnimationEvent::AnimationType m_currentAnimation = NetShared::AnimationEvent::AnimationType::Idle;
	float m_landingTimer = 0.f;
	float m_pickaxeTimer = 0.f;

	//Health regen
	double m_regenTimer = 0.0;
	const double m_regenTimerThreshold = 8.0;
	const float m_regenRate = 100.f / 3.f;

	// Powerups
	std::bitset<(size_t)PowerupType::LENGTH> m_powerupStates; // true/false if powerups are active or not

	// Camera
	const int m_linkedCameraIndex = 0;

	// Particles
	std::shared_ptr<ParticleSystem> m_diggingParticles;
	
	// Mineral deposit effect
	MineralDepositEffect m_depositEffect;

	// Tools
	Pickaxe m_pickaxe;
	std::unique_ptr<ExplosionTool> m_explosionTool;
	std::unique_ptr<MovementTool> m_movementTool;

	// Tool bobbing
	float3 m_toolBobbingPosOffset = float3(0.f);
	float3 m_toolBobbingPosOffsetStartReturn = float3(0.f);
	float m_toolBobbingPosAnimationValue = 0.f;	// input value for bobbing animation
	float m_toolBobbingPosReturnAnimationValue = 0.f;	// input value for bobbing animation
	float m_toolBobbingPosAnimationSpeed = 5.f;	// multiplier for value
	float3 m_toolBobbingOldPos = float3(0.0f); // player pos previous frame
	
	// on ground continuous
	float m_timeNotOnGround = 0.f;	// m_onGround constantly fluctuates while on ground, even standing still. This hopes to be more reliable for continuous onGround behaviur

	// Headlamp
	const std::string m_headlampLightCookie = "lightCookie.jpg";
	const float m_headlampIntensity = 6.f;
	Spotlight m_headlamp = Spotlight(float3(), m_headlampIntensity, float3(1.f), float3(1.f), DegreeToRadian(30.f), 2);
	const float m_headlampFadeDuration = 0.3f;
	float m_headlampFadeTimer = m_headlampFadeDuration;

	// Physics
	physx::PxController* m_characterController;
	bool m_onGround; // is the player touching the ground
	bool m_landed; // did the player hit the ground this frame after being in the air for [m_airTimeLimit]s 
	float m_airTime = 0.0f;
	const float m_airTimeLimit = 0.3f;

	float m_rotationSpeed = 0.0025f;
	const float m_movementSpeed = 1.6f; // speed of the player (units/seconds)
	const float m_desiredSpeedInAir = m_movementSpeed; // speed in air is the same as movement speed
	const float m_inAirAcceleration = 0.00001f; // how quickly the player reaches max velocity (0 = instantly, 1 = never)
	const float m_slopeLimit = 0.6f; // slope angle when it is too steep (0 = wall, 1 = floor)

	float m_jumpMaxTime = 0.25f; // how long in seconds after the player leaves the ground that he can still jump
	float m_jumpTimer = m_jumpMaxTime; // countdown timer for the jump
	const float m_jumpForce = 4.f;
	bool m_jumpedDuringFrame = false;

	bool m_collisionsOnMove = false; // any collisions in controller::move 
	float3 m_latestCollisionNormal; // latest collision normal in controller::move 

	const float m_pickaxeKnockBackStrength = 2.0f; // Knockback force (multiplied with normalized direction)
	const float m_knockbackNoFrictionTime = 0.3f; // Total duration without friction after knockback event
	float m_knockbackFrictionTimer = 0.0f;

	// Sounds
	Sound m_takeDamageSound;
	Sound m_regenHealthSound;

	float m_mineralsPerVolumeUnit;
	float m_mineralCollection = 0.f;

	// Private event functions
	void sendHealthFeedback();
	void sendMineralsToHUD();
	void onEvent(const Event* e);

	void _draw(const float4x4& matrix) override;

	physx::PxRaycastBuffer hitscanRay();
	physx::PxSweepBuffer hitscanSphere();
	physx::PxSweepBuffer hitscanSphere(float radius, float offset, float range);

	//Pickaxe swing functions
	void onPickaxeSwing();
	void pickaxeDestroyTerrain();
	bool raycastForHitables();
	void sweepForEnemyPlayers();
	void damageRayWorms();
	void dropMinerals();
	void checkForMineralDrop();

	//Health regen functions
	void regenerateHealth(double dt);

	// Tool bobbing
	void updateToolBobbing(double dt);

	// Physics
	void initPhysicsFilter();
	void move(float3 dir, float dt, physx::PxControllerFilters filter = physx::PxControllerFilters());
	void onShapeHit(const physx::PxControllerShapeHit& hit) override;
	void onControllerHit(const physx::PxControllersHit& hit) override;
	void onObstacleHit(const physx::PxControllerObstacleHit& hit) override;
	physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxShape& shape, const physx::PxActor& actor) override;
	physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxController& controller) override;
	physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxObstacle& obstacle) override;
	physx::PxQueryHitType::Enum preFilter(const physx::PxFilterData& filterData, const physx::PxShape* shape, const physx::PxRigidActor* actor, physx::PxHitFlags& queryFlags) override;
	physx::PxQueryHitType::Enum postFilter(const physx::PxFilterData& filterData, const physx::PxQueryHit& hit) override;

	DirectX::BoundingBox getLocalBoundingBox() const override;


public:
	PlayerClient();
	~PlayerClient();

	void initialize();
	void update(double dt);
	std::string getName();
	ClientID getId();
	bool isOnGround();
	bool isOnGroundContinuous(float time = 0.1f);	// isOnGround constantly fluctuates while on ground, even standing still. This hopes to be more reliable for continuous onGround behaviur
	bool isAlive();
	void hideTools(bool hide);

	void respawn();

	void setName(std::string name = Client::getInstance()->m_name);
	void setMinerals(int nrOfMinerals);
	void addMinerals(int nrOfMinerals);
	void setId();
	void setRespawnPoint(float3 p);

	void setPosition(float3 position) override;
	float3 getCenterPosition() const;

	// Powerups
	bool isPowerupActive(PowerupType type) const;

	void changeAnimation( NetShared::AnimationEvent::AnimationType enumType, float speed = 1.f);

	void setPowerupPickUp(bool state);
	bool isPickingUpPowerups() const;

	// Character Controller Interface
	bool isJumping() const override; // Returns true if jumped current frame, false otherwise.

	// Player Interface
	GameObject* getObject() override;
	float getMaxHealth() const override;
	float getHealth() const override;
	int getBagScore() const override;
	int getBankScore() const override;
	bool isAlive() const override;
	void dealDamage(float damage, ClientID sourceID, NetShared::DamageType damageType, float3 knockback) override;
};
