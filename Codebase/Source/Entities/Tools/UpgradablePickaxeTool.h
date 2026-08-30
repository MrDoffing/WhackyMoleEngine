#pragma once
#include "MeleeTool.h"
#include "DrawableAnimation.h"
#include "SoundEntity.h"
#include "EventListener.h"

class UpgradablePickaxeTool : public MeleeTool, EventListener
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
	const float m_hitAnim_hitsPerSecond = 2.4f;
	const float m_hitAnim_speed = (m_hitAnim_fullDuration * m_hitAnim_hitsPerSecond); // Animation speed required to hit at specific rate

	InstanceID m_throwedPickaxe = INSTANCE_ID_NULL;

	const float THROWED_PICKAXE_COOLDOWN = 1.f; // Time until player can throw pickaxe again
	float m_throwedCooldownTimer = 0.f;

private:
	void setState(State state);

	void _draw(const float4x4& matrix) override;
	void _update(float dt) override;

	void onEvent(const Event* e) override;

public:

	/* Public ExplosionTool Interface */
	void onEquipped() override;
	void onUnequipped() override;
	bool isActive() const override;
	void updateInteraction(float dt) override;
	void reset() override;
	/* ------------------------------ */

	void onInitilization() override;
	static float4x4 getDrawTransform(DrawableAnimation& player);
	UpgradablePickaxeTool();
};