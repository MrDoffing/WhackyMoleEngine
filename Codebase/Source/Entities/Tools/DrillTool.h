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
	State m_state = State::Idle;

	bool m_digActionPressed = false;
	
	float m_drillTimer = 0.f;
	float m_shakeTimer = 0.f;
	const float m_drillAnim_hitsPerSecond = 5.f; // attacks per second
	const float m_drillAnim_beginDuration = 0.35f; // windup time in seconds
	const float m_drillAnim_endDuration = 0.35f; // winddown time in seconds

	SoundEntity m_drillActive;
	SoundEntity m_drillWindUp;
	SoundEntity m_drillWindDown;

private:
	void setState(State state);

	void _draw(const float4x4& matrix) override;
	void _update(float dt) override;

public:

	/* Public ExplosionTool Interface */
	void onEquipped() override;
	void onUnequipped() override;
	bool isActive() const override;
	void updateInteraction(float dt) override;
	void reset() override;
	/* ------------------------------ */

	void onInitilization() override;

	DrillTool();

	static float4x4 getDrawTransform(DrawableAnimation& player);
	
};