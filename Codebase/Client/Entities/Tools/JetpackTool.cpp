#include "pch.h"
#include "JetpackTool.h"
#include "Controls.h"
#include "Events.h"

void JetpackTool::_draw(const float4x4& matrix)
{
}

void JetpackTool::_update(double dt)
{
	if (m_active) {
		bool mayUse = (m_charge > 0);
		if (mayUse && Controls::controlDown(Controls::JUMP)) {
			m_charge = max(m_charge - (float)dt, 0.f);

			{ // set thruster pitch
				float pitchFactor = pow(1.f - m_charge / m_maxCharge, 10.f); // full charge to empty charge: 0 -> 1
				float pitch = Lerp<float>(1.f, 0.5f, pitchFactor);
				m_thrusterSound.setPitch(pitch);
			}

			float velY = getController().getVelocity().y;
			if (velY < m_desiredVelY)
				getController().addForce(float3::Up * m_force * (float)dt);
		}
		else {
			// stopped using thruster
			m_active = false;
			m_chargeDelayTimer = m_chargeDelayDuration;
			m_thrusterSound.stop();
		}
	}
	else {
		m_chargeDelayTimer = max(m_chargeDelayTimer - (float)dt, 0.f);
	}

	if (!m_active && m_chargeDelayTimer == 0.f) {
		m_charge = min(m_charge + (float)dt, m_maxCharge);
	}

	if (m_dashTimer > 0) {
		m_dashTimer = max(m_dashTimer - (float)dt, 0.f);
		getController().setVelocity(m_dashForceDir * Lerp<float>(1.f, 0.5f, 1.f - m_dashTimer / m_dashDuration));
	}

	{ // sendHookCooldownToHUD
		GrapplingCooldownEvent event;
		event.percentage = 1.f - m_charge / m_maxCharge;
		event.dispatch();
	}
}

void JetpackTool::updateInteraction(double dt)
{
	// jetpack shall not be usable after player has jumped for a short duration
	if (getController().isJumping()) {
		m_jumpDelayTimer = m_jumpDelayDuration;
	}
	else {
		m_jumpDelayTimer = max(m_jumpDelayTimer - (float)dt, 0.f);
	}

	// Jetpack activation logic
	bool mayUse = (m_charge > 0 && m_jumpDelayTimer == 0.f);
	if (!m_active && mayUse && Controls::controlDown(Controls::JUMP)) {
		m_active = true;
		m_thrusterSound.play();
	}

	// Dash logic
	float3 horMov = Controls::getHorizontalMovementInput();
	if (IO::keyPressed(DirectX::Keyboard::LeftShift)) {
		if (m_dashChargeCost <= m_charge) {
			m_charge -= m_dashChargeCost;

			float3 dashForce = float3::Up;
			if (horMov.LengthSquared() > 0.f) {
				float3 forward = Normalize(getForward() * float3(1, 0, 1));
				float3 right = getRight();
				dashForce = forward * horMov.z + right * horMov.x;
			}
			dashForce *= m_dashForce;
			m_dashTimer = m_dashDuration;
			m_dashForceDir = dashForce;

			// Activate
			m_active = true;
			m_thrusterSound.play();
		}
	}
}

void JetpackTool::reset()
{
}

bool JetpackTool::isMovementActive() const
{
	return m_active;
}

JetpackTool::JetpackTool(CharacterController& controller) :
	MovementTool(MovementToolType::Jetpack, controller)
{
	m_thrusterSound.setSound("thruster");
	m_thrusterSound.setVolume(1.2f);
	m_thrusterSound.setEffects(false); // no reverb or attenuation
}
