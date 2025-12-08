#pragma once
#include "MeleeTool.h"
#include "DrawableAnimation.h"
#include "SoundEntity.h"
#include "ParticleSystem.h"

class VacuumTool : public MeleeTool
{
private:
	enum class State {
		Idle,
		Sucking,
		Spitting,
	};
	State m_state = State::Idle;

	bool m_actionPressed = false;
	float m_hitAnim_timer = 0.f;

	float m_digRange = 2.5f;
	float m_digRadius = 0.5f;
	float m_digStrength = 0.05f;
	float m_buildRange = 5.f;
	float m_buildRadius = 0.7f;
	float m_buildStrength = 0.15f;

	const float m_cycleDuration = 0.05f;
	float m_cycleTimer = 0.f;

	const float m_storageCapacity = 10.f;
	float m_storageCurrent = m_storageCapacity;

	std::shared_ptr<ParticleSystem> m_suckEffect;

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
	static float4x4 getDrawTransform(DrawableAnimation& player);
	VacuumTool();
};