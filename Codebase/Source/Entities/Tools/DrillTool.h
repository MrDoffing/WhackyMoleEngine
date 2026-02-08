#pragma once
#include "MeleeTool.h"
#include "DrawableAnimation.h"
#include "DrawableMesh.h"

class DrillTool : public MeleeTool
{
private:
	enum class State {
		Idle,
		DrillBegin,
		DrillEnd,
		Digging,
		BoxingGlovePunch,
		BoxingGloveRetract
	};
	State m_state = State::Idle;

	bool m_digActionPressed = false;
	bool m_specialActionPressed = false;
	
	float m_drillTimer = 0.f;
	float m_shakeTimer = 0.f;
	float m_boxingGloveRetractTimer = 0.0f;
	float m_boxingGlovePunchTimer = 0.0f;
	float m_hitCheckTimer = 0.f;
	const float m_drillAnim_hitsPerSecond = 5.f; // attacks per second
	const float m_drillAnim_beginDuration = 0.35f; // windup time in seconds
	const float m_drillAnim_endDuration = 0.35f; // winddown time in seconds
	const float m_hitCheckInterval = 0.1f;

	const float m_boxingGlovePunchDuration = 0.5f;
	const float m_boxingGloveRetractDuration = 0.8f;

	float m_punchCurrentRange = 0.f;
	const float m_punchMaxRange = 1.f;
	const float m_punchKnockback = 15.f;
	const float m_punchDamage = 10.f;
	const float m_punchRadius = 0.5f;
	const float m_springScaleFactor = 1.f / 0.18f; // 0.18 is the lenght of the spring

	SoundEntity m_drillActive;
	SoundEntity m_drillWindUp;
	SoundEntity m_drillWindDown;
	SoundEntity m_boxingGlovePunch;
	SoundEntity m_springBoing;

	DrawableMesh m_springMesh;
	DrawableMesh m_boxingGloveMesh;

	DrawableMesh m_debugDamageArea;

private:
	void setState(State state);
	float springAnimation(float x);
	bool punchHit(float dt);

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