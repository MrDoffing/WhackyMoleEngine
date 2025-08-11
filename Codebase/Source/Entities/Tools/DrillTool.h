#pragma once
#include "MeleeTool.h"
#include "DrawableAnimation.h"

class DrillTool : public MeleeTool
{
private:
	enum class State {
		Idle,
		DrillBegin,
		DrillEnd,
		Digging
	};
	enum class AnimationId {
		Idle,
		DigBegin,
		DigEnd,
		LENGTH
	};
	State m_state = State::Idle;
	AnimationId m_animId = AnimationId::Idle;

	bool m_digActionPressed = false;
	DrawableAnimation m_animation;
	
	const float m_drillDestructionDuration = 0.20f;
	float m_drillTimer = 0.f;
	float m_shakeTimer = 0.f;

	SoundEntity m_drillActive;
	SoundEntity m_drillWindUp;
	SoundEntity m_drillWindDown;

private:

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

	DrillTool();

	static float4x4 getDrawTransform(DrawableAnimation& player);
	
};