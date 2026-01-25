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
		Special
	};
	State m_state = State::Idle;
	PlayerState& m_playerState;

	bool m_digActionPressed = false;
	bool m_specialActionPressed = false;
	
	float m_flamerTimer = 0.f;
	float m_drillTimer = 0.f;
	float m_shakeTimer = 0.f;
	const float m_flamer_hitInterval = 0.2f;
	const float m_drillAnim_hitsPerSecond = 5.f; // attacks per second
	const float m_drillAnim_beginDuration = 0.35f; // windup time in seconds
	const float m_drillAnim_endDuration = 0.35f; // winddown time in seconds

	const float m_flamerRange = 1.5f;
	const float m_flamerRadius = 0.5f;
	const float m_flamerDamage = 5.0f;

	ParticleSystem m_flamerFlames;

	DrawableMesh m_debugDamageArea;

	SoundEntity m_drillActive;
	SoundEntity m_drillWindUp;
	SoundEntity m_drillWindDown;

	SoundEntity m_flamerIgnite;
	SoundEntity	m_flamerActive;

private:
	void setState(State state);
	void flamerDealDamage(float dt);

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

	DrillTool(PlayerState& playerState);

	static float4x4 getDrawTransform(DrawableAnimation& player);
	
};