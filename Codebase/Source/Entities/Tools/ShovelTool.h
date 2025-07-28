#pragma once
#include "MeleeTool.h"
#include "DrawableAnimation.h"
#include "SoundEntity.h"

class ShovelTool : public MeleeTool
{
private:
	enum class State {
		Idle,
		Digging
	};
	enum class AnimationId {
		Hit,
		Idle,
		Miss,
		Dig,
		LENGTH
	};
	State m_state = State::Idle;
	AnimationId m_animId = AnimationId::Idle;

	bool m_digActionPressed = false;
	DrawableAnimation m_animation;
	float m_hitThresholdForAnimation = 10.f / 60.f; // hit is on 10:th frame. Animation is 60 hz.

	SoundEntity m_sound_swing;
	SoundEntity m_sound_hit;

private:
	bool canReachTerrain() const;

	void setAnimation(AnimationId id);
	void setState(State state);

	void _draw(const float4x4& matrix) override;
	void _update(double dt) override;

public:

	/* Public ExplosionTool Interface */
	void onEquipped() override {}
	void onUnequipped() override;
	bool isActive() const override;
	void updateInteraction(double dt) override;
	void reset() override;
	/* ------------------------------ */

	void onInitilization() override;

	ShovelTool();

	static float4x4 getDrawTransform(DrawableAnimation& player);
};