#pragma once
#include "DrawableMesh.h"
#include "Client.h"
#include "Pickaxe.h"
#include "Physics.h"
#include "GrapplingHook.h"
#include "SceneItem.h"
#include "Spotlight.h"
#include "ParticleSystem.h"
#include "EventListener.h"
#include "Powerup.h"
#include "MineralDepositEffect.h"

class PlayerClient : public DrawableMesh, public physx::PxUserControllerHitReport, public physx::PxControllerBehaviorCallback, public SceneItem, public EventListener
{
private:
	// Player information
	std::string m_name;
	int m_playerId;
	int m_minerals;
	float m_maxHealth;
	float m_currentHealth;
	int m_tempSaveMineralValue = 0; // Used for saving the amount of minerals in inventory for deathevent to be printed in UI

	// Offline/Sandbox variables
	int m_sandboxInventory = 0;

	// Player states
	bool m_dead;
	bool m_respawned;
	bool m_haveAttacked;
	float m_respawnCooldown;
	float3 m_respawnPoint;

	int m_droppedShardId = 1;

	NetShared::AnimationEvent::AnimationType m_currentAnimation = NetShared::AnimationEvent::AnimationType::Idle;
	float m_landingTimer = 0.f;
	float m_pickaxeTimer = 0.f;

	//Health regen
	double m_regenTimer = 0.0;
	const double m_regenTimerThreshold = 6.0;
	const float m_regenRate = 100.f / 3.f;

	// Powerups
	double m_powerupDurationCluster = 20.f;
	double m_powerupDurationQuickGrapple = 30.f;
	double m_powerupDurationQuickPick = 20.f;
	double m_powerupDurationEnemyOnScanner = 30.f;

	double m_powerupTimeCluster = 0.f;
	double m_powerupTimeQuickGrapple = 0.f;
	double m_powerupTimeQuickPick = 0.f;
	double m_powerupTimeEnemyOnScanner = 0.f;

	const float m_quickPickMultiplier = 5;

	// Camera
	const int m_linkedCameraIndex = 0;

	// Particles
	std::shared_ptr<ParticleSystem> m_diggingParticles;
	
	// Mineral deposit effect
	MineralDepositEffect m_depositEffect;

	// Tools
	Pickaxe m_pickaxe;
	const float m_pickaxeDamage = 30.f;
	const float m_pickaxeRange = 0.84f; // used when raycasting against bugs
	GrapplingHook m_grapplingHook;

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
	Spotlight m_headlamp = Spotlight(float3(), float3(1.f), 10, DirectX::XM_PI / 5, 10, float3(1.f), float3(1.f));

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
	const float m_slopeLimit = 0.4f; // slope angle when it is too steep (0 = wall, 1 = floor)
	float3 m_velocity;

	float m_jumpMaxTime = 0.25f; // how long in seconds after the player leaves the ground that he can still jump
	float m_jumpTimer = m_jumpMaxTime; // countdown timer for the jump
	const float m_jumpForce = 4.f;
	const float m_dashForce = 4.f;

	bool m_collisionsOnMove = false; // any collisions in controller::move 
	float3 m_latestCollisionNormal; // latest collision normal in controller::move 

	// Sounds
	Sound m_takeDamageSound;
	Sound m_regenHealthSound;

	Sound m_quickPickIdle;
	Sound m_quickPickActive;

	// Private event functions
	void sendHookReachabilityToHUD();
	void sendHookCooldownToHUD();
	void sendHookChargesToHUD();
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

	// Powerups
	void updatePowerupTimes(double dt);

	// Tool bobbing
	void updateToolBobbing(double dt);
public:
	PlayerClient();
	~PlayerClient();

	void initialize();
	void update(double dt);
	std::string getName();
	float getMaxHealth() const;
	float3 getVelocity() const;
	int getId();
	bool isOnGround();
	bool isOnGroundContinuous(float time = 0.1f);	// isOnGround constantly fluctuates while on ground, even standing still. This hopes to be more reliable for continuous onGround behaviur
	bool isAlive();
	void hideTools(bool hide);

	void respawn();

	void setName(std::string name = Client::getInstance()->m_name);
	void takeDamage(float damage = 0, int sourceID = Client::getInstance()->m_clientId, int targetID = Client::getInstance()->m_clientId, NetShared::DamageType damageType = NetShared::DamageType::Max);
	void setMinerals(int nrOfMinerals);
	void addMinerals(int nrOfMinerals);
	void setId();
	void setRespawnPoint(float3 p);

	void applyForce(float3 force);
	void setVelocity(float3 force);

	void move(float3 dir, float dt, physx::PxControllerFilters filter = physx::PxControllerFilters());
	void setPosition(float3 position) override;

	void onShapeHit(const physx::PxControllerShapeHit& hit) override;
	void onControllerHit(const physx::PxControllersHit& hit) override;
	void onObstacleHit(const physx::PxControllerObstacleHit& hit) override;

	physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxShape& shape, const physx::PxActor& actor) override;
	physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxController& controller) override;
	physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxObstacle& obstacle) override;

	// Powerups
	bool isPowerupActive(PowerupType type) const;
	double getPowerupTimer(PowerupType type) const;

	double getClusterDuration();
	double getQuickGrappleDuration();
	double getQuickPickDuration();
	double getEnemyOnScannerDuration();
	void changeAnimation( NetShared::AnimationEvent::AnimationType enumType, float speed = 1.f);
	
};
