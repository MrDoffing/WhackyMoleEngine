#pragma once
#include "GrapplingRope.h"
#include "SceneItem.h"
#include "DrawableAnimation.h"
#include "SoundEntity.h"
#include "CharacterController.h"

class GrapplingHook : public DrawableObject, public SceneItem
{
public:
	enum HookState {
		Hook_Inactive = 0,
		Hook_Throw = 1,
		Hook_Grabbed = 2,
		Hook_Retract = 3
	};
private:
	CharacterController* m_controller = nullptr;

	const std::string m_grapplingHookFbx_default = "grapplingHookAnimated.fbx";
	const std::string m_grapplingHookFbx_gold = "grapplingHookGoldAnimated.fbx";

	GrapplingRope m_rope;
	Transformation m_hookTransform;
	DrawableAnimation m_hookAnim;

	enum HookAnimId {
		Return,
		Throw,
		Deactivate,
		Activate,
		Idle
	};
	enum class HookIdleAnimState {
		Idle,
		Activating,
		Deactivating
	} m_hookIdleAnimState = HookIdleAnimState::Deactivating;
	float m_hookOpenCloseAnimSpeed = 2.0f;

	// Grappling Hook Settings
	// Base settings
	const float m_hookBaseMaxDistance = 6.f; // hook grab distance reset value // previous: 5.f
	const float m_hookBaseThrowSpeed = 20; // velocity of hook when throwing
	const float m_hookBaseRetractSpeed = -10; // velocity of hook when retracting
	const float m_hookBaseMaxVelocity = 7; // maximum velocity of target

	// variables
	float3 m_hookLocalBasePosition = float3(-0.2f, -0.2f, 0.2f);
	float m_hookBaseScale = 0.03f;
	float m_hookThrowSpeed = m_hookBaseThrowSpeed; // velocity of hook when throwing
	float m_hookRetractSpeed = m_hookBaseRetractSpeed; // velocity of hook when retracting
	float m_hookMaxDistance = m_hookBaseMaxDistance; // hook grab distance 
	float m_hookMaxVelocity = m_hookBaseMaxVelocity; // maximum velocity of target
	float m_pullAcceleration = 0.0001f; // targets acceleration. 0=instant, 1=none (0.0001f)
	float m_hookRopeMinLength = 0.5f; // minimum distance until no force is applied to target
	float m_hookForceFalloffDistance = 1.f; // distance between full force and no force (used to smooth rope pull force when at minimum rope length)
	float m_hookAgainstWallOffset = 0.1f; // distance away from grabbed terrain (hook has small offset so that it isnt inside the terrain)
	float m_hookMaxCooldown = 1.75f; // time in seconds of cooldown for using the grappling hook

	// Behavior Variables
	float m_hookFactor = 0; // animation factor [0, 1]
	float m_hookCooldown = 0.f; // hook cooldown timer
	bool m_hookGrab = false; // is grabbing terrain
	bool m_hookGrabability = false; // is able to grab terrain
	HookState m_hookState = Hook_Inactive; // hook state (defines behavior)
	float3 m_hookStart; // start position when throwing hook
	float3 m_hookForward; // forward direction when throwing hook
	float3 m_hookGrabNormal; // hook normal when grabbing terrain
	float3 m_hookDest; // destination for hook when throwing

	int m_grapplingMaxCharges = 3;
	int m_grapplingCharges = m_grapplingMaxCharges;

	bool m_previousActivation = false; // previous activation state
	bool m_activated = false; // is activated this call
	bool m_ignoreActivation = false; // hook will not be thrown if the previous throw failed to hit terrain and the player is still pressing the hook button.

	bool m_applyForce = true; // should apply force to player?

	//Only used for enemy grappling hooks
	bool m_enemy;
	float3 m_startPos = float3(0.0f);
	float3 m_startDir = float3(0.0f);

	// Sound
	SoundEntity m_hookShootSound;
	SoundEntity m_hookHitSound;
	SoundEntity m_hookRelease;
	SoundEntity m_hookFly;
	Sound m_reelInSound;

	// Powerup setting
	bool m_infinitePowerupActive = false;

private:
	bool raycastWorld(float3 rayPosition, float3 rayDirection, float& distance, float3& intersectionPoint, float3& intersectionNormal);

	void decreaseHookCooldown(double dt);

	void _draw(const float4x4& matrix);

public:
	void setLocalHookBasePosition(float3 pos);

	/* Returns current hook state (inactive, throwing, grabbed or retracting) */
	HookState getHookState() const;
	/* Returns remaining cooldown between [0, 1] (normalized) */
	float getCooldown() const;
	/* Returns number of remaining charges of the grappling hook */
	int getRemainingCharges() const;
	/* Returns true or false depending on if hook can reach a surface */
	bool getHookGrabability() const;

	float3 getHookDestination() const;

	/* Update the grappling hook behavior */
	void update(double dt);

	/*
	Activate grappling hook.
	Need to continously call method to grab terrain.
	Stop calling method when the grappling should retract.
	*/
	void activate();
	/* Force hook to retract */
	void retractHook();

	/* Restarts behavior to original state */
	void reset();

	/* true or false if the grappling hook should apply force to the player when grabbed */
	void usePullForce(bool state);

	//Set that the hook belongs to an enemy
	void setEnemy(bool state = true);
	
	//Only used for enemy hooks to help with network delay
	void setStartData(float3 pos, float3 dir);

	// Used when quick grapple powerup is active to keep charges at max
	void setChangesToMax();
	void setInfiniteRange(bool active);

	//void load(std::string meshName);
	GrapplingHook(CharacterController* controller = nullptr);
	~GrapplingHook();
};

