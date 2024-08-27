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

	SoundEntity m_drillMining;
	SoundEntity m_drillRev;
	SoundEntity m_drillRunning;
	SoundEntity m_drillStart;

	Timer m_hitTimer;
	Timer m_revTimer;
	bool m_startRevTimer;
	const double m_minningResetTime = 1.0;
	const double m_revStartTime = 0.463;

private:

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

	DrillTool();
};