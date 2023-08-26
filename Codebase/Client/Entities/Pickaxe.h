#pragma once
#include "DrawableAnimation.h"
#include "Sound.h"

struct MeleeWeaponSettings
{
	float sweepHitSphereRadius = 0.2f; // sweep sphere radius
	float sweepOffset = 0.05f; // sweep offset from origin position
	float sweepRange = 0.6f; // sweep distance

	float damage = 30.f; // damage per hit
	float hitRange = 0.84f; // max raycast distance (used when raycasting against bugs)
	float speed = 1.f; // animation speed
};

class Pickaxe : public DrawableObject {
public:
	enum class State {
		Idle,
		Digging
	};
private:
	enum class AnimationId {
		Idle,
		Dig1,
		Dig2,
		Dig3,
		LENGTH
	};
	State m_state = State::Idle;
	AnimationId m_animId = AnimationId::Idle;

	MeleeWeaponSettings m_meleeWeaponSettings_default;
	MeleeWeaponSettings m_meleeWeaponSettings_fastPickaxe;

	bool m_hasPowerup = false;
	bool m_isDigging = false;
	bool m_isAttacking = false;
	bool m_hasAttacked = false;
	DrawableAnimation m_animation;
	float m_hitThresholdForAnimation = 10.f / 60.f; // hit is on 10:th frame. Animation is 60 hz.

	Sound m_quickPickIdle;
	Sound m_quickPickActive;

private:
	void _draw(const float4x4& matrix) override;

	AnimationId getAnimationIdFromState(State state) const;
	void setAnimation(AnimationId id);
	void setState(State state);

public:
	State getState() const;
	const MeleeWeaponSettings& getStats() const;

	void init();
	void update(double dt);

	// Set if pickaxe has fast pickaxe powerup
	void setPowerupState(bool state);
	bool hasPowerup() const;

	// Sets if pickaxe is digging.
	// If set to false, the animation will finish the animation before switching.
	void setDigging(bool state);

	// returns true if pickaxe striked this frame.
	bool checkAttack() const;

	Pickaxe();
};
