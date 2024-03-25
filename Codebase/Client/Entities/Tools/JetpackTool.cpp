#include "pch.h"
#include "JetpackTool.h"
#include "Controls.h"
#include "Events.h"

void JetpackTool::_draw(const float4x4& matrix)
{
}

void JetpackTool::_update(double dt)
{
	if (m_waitForDelay) {
		m_chargeDelayTimer += (float)dt;
		if (m_chargeDelayTimer >= m_chargeDelayDuration) {
			// reset
			m_waitForDelay = false;
			m_chargeDelayTimer = 0.f;
		}
	}
	LOG_MESSAGE(std::to_string(m_chargeDelayTimer));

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
			m_active = false;
			m_waitForDelay = true;
			m_thrusterSound.stop();
		}
	}

	if (!m_active && !m_waitForDelay) {
		m_charge = min(m_charge + (float)dt, m_maxCharge);
	}

	{ // sendHookCooldownToHUD
		GrapplingCooldownEvent event;
		event.percentage = 1.f - m_charge / m_maxCharge;
		event.dispatch();
	}
}

void JetpackTool::updateInteraction(double dt)
{
	bool mayUse = (m_charge > 0);
	if (mayUse && Controls::controlPressed(Controls::JUMP)) {
		m_active = true;
		m_thrusterSound.play();
	}
	//float3 horMov = Controls::getHorizontalMovementInput();
	//if (IO::keyPressed(DirectX::Keyboard::LeftShift)) {
	//	if (m_dashChargeCost <= m_charge) {
	//		m_charge -= m_dashChargeCost;
	//		getController().addForce(horMov * m_dashForce);
	//	}
	//}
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
