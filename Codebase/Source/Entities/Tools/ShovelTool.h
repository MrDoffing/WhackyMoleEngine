#pragma once
#include "MeleeTool.h"
#include "DrawableAnimation.h"
#include "SoundEntity.h"

class ShovelTool : public MeleeTool
{
private:
	enum class State {
		Idle,
		Digging,
		Throwing_Begin,
		Throwing_Active
	};
	State m_state = State::Idle;

	bool m_digActionPressed = false;
	float m_hitAnim_timer = 0.f;
	const float m_hitAnim_hitThreshold = 11.f / 30.f; // time when tool destroys world (frame/hz, 30hz animation)
	const float m_hitAnim_fullDuration = 25.f / 30.f; // time until tool animation is done (frame/hz, 30hz animation)
	const float m_hitAnim_hitsPerSecond = 1.2f;
	const float m_hitAnim_speed = (m_hitAnim_fullDuration * m_hitAnim_hitsPerSecond); // Animation speed required to hit at specific rate

	SoundEntity m_sound_swing;
	SoundEntity m_sound_hit;

	InstanceID m_throwedShovel = INSTANCE_ID_NULL;

	const float THROWED_SHOVEL_COOLDOWN = 1.f; // Time until player can throw shovel again
	float m_throwedCooldownTimer = 0.f;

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