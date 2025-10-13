#pragma once
#include "MovementTool.h"
#include "SoundEntity.h"
#include "ParticleSystem.h"
#include "DrawableMesh.h"
#include "DrawableAnimation.h"

class JetpackTool : public MovementTool {
private:
	bool m_active = false;
	const float m_maxCharge = 4.f; // seconds of use time before needing to recharge
	const float m_rechargeDuration = 2.5f; // seconds for charge to go from empty to full when recharging.
	float m_charge = m_maxCharge;
	const float m_force = 25.f;
	const float m_desiredVelY = 2.5f;

	const float m_chargeDelayDuration = 1.5f; // seconds until jetpack starts charging after being unused.
	float m_chargeDelayTimer = 0.f;

	const float m_dashForce = 7.f;
	const float m_dashChargeCost = m_maxCharge / 5.f;
	const float m_dashDuration = 0.35f;
	float m_dashTimer = 0.f;
	float3 m_dashForceDir;

	// Jump delay params
	const float m_jumpDelayDuration = 0.4f;
	float m_jumpDelayTimer = 0.f; // jetpack shall not be usable after player has jumped for a short duration

	//bool m_halfFuelWarningReady = true;
	//const float m_lowFuelPercentage = 0.20f;
	//const float m_fuelWarningPercentage = 0.10f;
	const float m_fuelSputteringPercentage = 0.50f;

	DrawableMesh m_jetpackMesh;

	Sound m_jetpackThrusterSound;
	SoundEntity m_jetpackActivateSound;
	SoundEntity m_jetpackDashSound;
	//SoundEntity m_halfFuelWarning;
	//SoundEntity m_lowFuelAlarm;
	Sound m_lowFuelSputtering;

	ParticleSystem m_system_leftThruster;
	ParticleSystem m_system_rightThruster;

	ParticleSystem m_system_leftThrusterDash;
	ParticleSystem m_system_rightThrusterDash;

private:
	void _draw(const float4x4& matrix) override;
	void _update(float dt) override;

public:
	/* Public MovementTool Interface */
	void updateInteraction(float dt) override;
	void reset() override;
	bool isMovementActive() const override;
	/* ------------------------------ */
	void setColorAlpha(float alpha) override;


	JetpackTool(CharacterController& controller, PlayerState& playerState);

	static float4x4 getDrawTransform(DrawableAnimation& player);	
};