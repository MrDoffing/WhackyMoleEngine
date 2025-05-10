#pragma once
#include "GameObject.h"
#include "DrawableMesh.h"
#include "Network.h"
#include "Physics.h"
#include "GrapplingHook.h"
#include "SceneItem.h"
#include "Spotlight.h"
#include "ParticleSystem.h"
#include "EventListener.h"
#include "Powerup.h"
#include "MineralDepositEffect.h"
#include "CharacterController.h"
#include "ExplosionTool.h"
#include "MovementTool.h"
#include "MeleeTool.h"
#include "PlayerObject.h"
#include "PlayerState.h"
#include "SoundEntity.h"
#include "NuclearBombThrower.h"
#include "MineralMagnet.h"
#include "DrillRocketThrower.h"

enum class ActiveWeaponTool {
	MeleeTool,
	ExplosiveTool,
	LENGTH
};

namespace StateMachineEvent {
	enum Enum : UINT64 {
		OnDeath,
		OnRespawn,
		OnDamage,
		NoMovement, // wasd not pressed
		AnyMovement, // any of wasd pressed
		OnGrapple, // grappling hook is active
		OnGrappleRelease, // release grappling
		OnJump,
		OnFalling,
		OnLanding,
		Finished, // animation is finished
		OnEmote0,
		OnEmote1,
		OnEmote2,
		OnEmote3,
		OnEmote4,
		OnEmote5,
		OnEmote6,
		OnEmote7,
		OnEmote8,
		OnEmote9,
		LENGTH
	};
	const std::array<std::string, StateMachineEvent::LENGTH> AsStr = {
		"OnDeath",
		"OnRespawn",
		"OnDamage",
		"NoMovement",
		"AnyMovement",
		"OnGrapple",
		"OnGrappleRelease",
		"OnJump",
		"OnFalling",
		"OnLanding",
		"Finished",
		"OnEmote0",
		"OnEmote1",
		"OnEmote2",
		"OnEmote3",
		"OnEmote4",
		"OnEmote5",
		"OnEmote6",
		"OnEmote7",
		"OnEmote8",
		"OnEmote9"
	};
};
namespace StateMachineModeId {
	enum Enum : UINT64 {
		Idle,
		Run,
		JumpStart,
		Fall,
		Land,
		Die,
		TakeDamage,
		Grapple,
		Emote0,
		Emote1,
		Emote2,
		Emote3,
		Emote4,
		Emote5,
		Emote6,
		Emote7,
		Emote8,
		Emote9,

		LENGTH
	};
	const std::array<std::string, StateMachineModeId::LENGTH> AsStr = {
		"Idle",
		"Run",
		"JumpStart",
		"Fall",
		"Land",
		"Die",
		"TakeDamage",
		"Grapple",
		"Emote0",
		"Emote1",
		"Emote2",
		"Emote3",
		"Emote4",
		"Emote5",
		"Emote6",
		"Emote7",
		"Emote8",
		"Emote9",
	};
};

class PlayerClient : public PlayerObject, public CharacterController, public physx::PxUserControllerHitReport, public physx::PxControllerBehaviorCallback, public EventListener
{
private:
	class StateMachineGroup {
	private:
		UINT64 m_bits;
	public:
		StateMachineGroup() : m_bits(0) {}
		StateMachineGroup(UINT64 bits) : m_bits(bits) {}
		StateMachineGroup operator+(UINT64 bit) { return StateMachineGroup(m_bits + (1 << bit)); }
		StateMachineGroup operator+(StateMachineGroup group) { return StateMachineGroup(m_bits + group.m_bits); }
		StateMachineGroup operator-(UINT64 bit) { return StateMachineGroup(m_bits - (1 << bit)); }
		StateMachineGroup operator-(StateMachineGroup group) { return StateMachineGroup(m_bits - group.m_bits); }
		StateMachineGroup& operator+=(UINT64 bit) { m_bits += (1 << bit); return *this; }
		StateMachineGroup& operator+=(StateMachineGroup group) { m_bits += group.m_bits; return *this; }
		StateMachineGroup& operator-=(UINT64 bit) { m_bits -= (1 << bit); return *this; }
		StateMachineGroup& operator-=(StateMachineGroup group) { m_bits -= group.m_bits; return *this; }
		bool operator[](UINT64 bit) { return (m_bits >> bit) & 1; }
	};

	struct StateMachineTransition {
		StateMachineEvent::Enum m_event;
		StateMachineModeId::Enum m_target;
	};
	struct StateMachineMode {
		NetShared::AnimationEvent::AnimationType m_animationType;
		float m_animationSpeed = 1.f;
		std::vector<StateMachineTransition> m_transitions;
		StateMachineMode(NetShared::AnimationEvent::AnimationType animationType = NetShared::AnimationEvent::Idle, float animationSpeed = 1.f) : m_animationType(animationType), m_animationSpeed(animationSpeed) {}
	};
	std::array<StateMachineMode, StateMachineModeId::LENGTH> m_stateMachineModes;
	StateMachineModeId::Enum m_currentStateMachineMode = StateMachineModeId::Idle;
	void addStateMachineTransition(StateMachineModeId::Enum from, StateMachineModeId::Enum to, StateMachineEvent::Enum event);
	void addStateMachineTransition(StateMachineGroup fromGroup, StateMachineModeId::Enum to, StateMachineEvent::Enum stateEvent);
	void setupStateMachine();
	void updateStateMachine(double dt);
	void onStateMachineEvent(StateMachineEvent::Enum stateEvent);

	// Player information
	PlayerState* m_playerState = nullptr;
	std::string m_name;
	ClientID m_playerId = CLIENT_ID_NULL;
	bool m_godMode = false;

	bool m_stateMachine_isOngoing = false;
	DrawableAnimation m_animated_character;

	enum RegenerateState {
		Inactive, Begin, Active, End
	} m_regenerateState = RegenerateState::Inactive;

	NetShared::AnimationEvent m_syncAnimation;
	//NetShared::AnimationEvent::AnimationType m_currentAnimation = NetShared::AnimationEvent::AnimationType::Idle;
	float m_landingTimer = 0.f;
	float m_pickaxeTimer = 0.f;

	// Powerups
	const unsigned int m_powerupCapacity = 2;
	std::vector<PowerupType> m_powerupQueue;
	std::vector<std::shared_ptr<PowerupItem>> m_powerups;

	// Camera
	const int m_linkedCameraIndex = 0;

	// Particles
	std::shared_ptr<ParticleSystem> m_diggingParticles;

	// Mineral deposit effect
	MineralDepositEffect m_depositEffect;

	// Tools
	std::unique_ptr<MeleeTool> m_meleeTool;
	std::unique_ptr<ExplosionTool> m_explosionTool;
	std::unique_ptr<MovementTool> m_movementTool;
	ActiveWeaponTool m_activeWeaponTool = ActiveWeaponTool::MeleeTool;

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
	const float m_highImpactVelocityLimit = 6.0f;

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
	SoundEntity m_takeDamageSound;
	SoundEntity m_jumpSound;
	SoundEntity m_landedSound;
	SoundEntity m_landedHighSound;
	SoundEntity m_walkingSound;
	SoundEntity m_toolSwappingSound;
	Sound m_regenHealthSound;

	float m_mineralsPerVolumeUnit;
	float m_mineralCollection = 0.f;

	// Private event functions
	void sendHealthFeedback(float healthChanged);
	void sendMineralsToHUD();
	void onEvent(const Event* e);

	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

	// Mineral funcs
	void dropMinerals();

	// Powerups
	void updatePowerups(double dt);
	std::shared_ptr<PowerupItem> createPowerupItem(PowerupType type);

	// Tool bobbing
	void updateToolBobbing(double dt);

	// Weapon switching
	void updateWeaponSwitching(double dt);
	bool isWeaponActive(ActiveWeaponTool type) const;

	// Health Regeneration
	void handleRegeneration();

	// Physics
	void initPhysicsFilter();
	void move(float3 dir, float dt, physx::PxControllerFilters filter = physx::PxControllerFilters());
	void onShapeHit(const physx::PxControllerShapeHit& hit) override;
	void onControllerHit(const physx::PxControllersHit& hit) override;
	void onObstacleHit(const physx::PxControllerObstacleHit& hit) override;
	physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxShape& shape, const physx::PxActor& actor) override;
	physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxController& controller) override;
	physx::PxControllerBehaviorFlags getBehaviorFlags(const physx::PxObstacle& obstacle) override;

	// Third person visibility
	void updateVisibility(float distanceToCamera);

	/* I_PlayerEvents Interface */
	void onHealthChanged(float previousHealth) override;
	void onBagChanged(int previousBag)  override;
	void onBankChanged(int previousBank) override;
	void onDeath() override;
	void onRespawn(float3 position) override;
	void onRegenerate(bool isStarting) override;
	void onKnockback(float3 knockback) override;

public:
	PlayerClient();
	~PlayerClient();

	void triggerDigAnim(NetShared::AnimationEvent::AnimationType anim, float speed, RightArmAnimMode mode = RightArmAnimMode::Single);
	void resetDigAnim();
	DrawableAnimation& getAnimatedCharacter() { return m_animated_character; }

	DirectX::BoundingBox getLocalBoundingBox() const override;

	PlayerState* getPlayerState() const { return m_playerState; }

	void onInitilization() override;
	std::string getName();
	ClientID getId();
	bool isOnGround();
	bool isOnGroundContinuous(float time = 0.1f);	// isOnGround constantly fluctuates while on ground, even standing still. This hopes to be more reliable for continuous onGround behaviur

	void setGodMode(bool state);
	bool getGodMode() const;

	void setName(std::string name = Network::getInstance()->getName());
	void setId();

	void setPosition(float3 position) override;
	float3 getCenterPosition() const;

	// Character Controller Interface
	bool isJumping() const override; // Returns true if jumped current frame, false otherwise.

	// Powerups
	bool havePowerupCapacity();
	// Adds a powerup to the players powerup queue. If failed to pickup powerup, for example capacity is full, it returns false.
	bool pickupPowerup(PowerupType type);
};
