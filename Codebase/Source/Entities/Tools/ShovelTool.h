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
	State m_state = State::Idle;

	bool m_digActionPressed = false;
	float m_hitAnim_timer = 0.f;
	const float m_hitAnim_hitThreshold = 10.f / 60.f; // time when tool destroys world (hit on 11:th frame, 60hz)
	const float m_hitAnim_fullDuration = 50.f / 60.f; // time until tool animation is done (duration 20 frames, 60hz)


	SoundEntity m_sound_swing;
	SoundEntity m_sound_hit;

private:
	bool canReachTerrain() const;

	void setState(State state);

	void _draw(const float4x4& matrix) override;
	void _update(float dt) override;

public:

	/* Public ExplosionTool Interface */
	void onEquipped() override {}
	void onUnequipped() override;
	bool isActive() const override;
	void updateInteraction(float dt) override;
	void reset() override;
	/* ------------------------------ */

	void onInitilization() override;

	ShovelTool();

	static float4x4 getDrawTransform(DrawableAnimation& player);
};