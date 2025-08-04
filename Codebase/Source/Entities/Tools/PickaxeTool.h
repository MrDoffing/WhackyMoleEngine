#pragma once
#include "MeleeTool.h"
#include "DrawableAnimation.h"
#include "SoundEntity.h"

class PickaxeTool : public MeleeTool
{
private:
	enum class State {
		Idle,
		Digging,
		Throwing_Begin,
		Throwing_Active
	};
	enum class AnimationId {
		Idle,
		Dig1,
		Dig2,
		Dig3,
		Throw,
		Catch,
		LENGTH
	};
	State m_state = State::Idle;
	AnimationId m_animId = AnimationId::Idle;

	bool m_digActionPressed = false;
	DrawableAnimation m_animation;
	float m_hitThresholdForAnimation = 10.f / 60.f; // hit is on 10:th frame. Animation is 60 hz.

	InstanceID m_throwedPickaxe = INSTANCE_ID_NULL;

	const float THROWED_PICKAXE_COOLDOWN = 1.f; // Time until player can throw pickaxe again
	float m_throwedCooldownTimer = 0.f;

private:
	AnimationId getAnimationIdFromState(State state) const;
	void setAnimation(AnimationId id);
	void setState(State state);

	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

public:

	/* Public ExplosionTool Interface */
	void onEquipped() override;
	void onUnequipped() override;
	bool isActive() const override;
	void updateInteraction(double dt) override;
	void reset() override;
	/* ------------------------------ */

	void onInitilization() override;
	static float4x4 getDrawTransform(DrawableAnimation& player);
	PickaxeTool();
};