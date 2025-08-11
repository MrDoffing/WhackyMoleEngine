#include "pch.h"
#include "JetpackTool.h"
#include "Controls.h"
#include "Events.h"
#include "Scene.h"
#include "Localization.h"

void JetpackTool::_draw(const float4x4& matrix)
{
	m_system_leftThruster.draw();
	m_system_rightThruster.draw();
	m_system_leftThrusterDash.draw();
	m_system_rightThrusterDash.draw();

	float4x4 toolMatrix = getDrawTransform(getScene()->getPlayer().getAnimatedCharacter());
	m_jetpackMesh.draw(toolMatrix);
}

float4x4 JetpackTool::getDrawTransform(DrawableAnimation& player)
{
	const float3 toolOffset(0.f, 0.21, -0.11f);
	float4x4 boneMatrix = player.getBoneMatrix(0);
	float4x4 toolMatrix = float4x4::CreateScale(0.1f) * float4x4::CreateRotationX(DirectX::XM_PI / 2) * float4x4::CreateTranslation(toolOffset) * boneMatrix;

	return toolMatrix;
}

void JetpackTool::_update(double dt)
{
	if (!m_system_leftThruster.isLinked() && SceneItem::isLinked()) {
		m_system_leftThruster.link(SceneItem::getScene());
		m_system_leftThruster.loadPreset("jetpackThruster");
		m_system_leftThruster.lookTo(float3::Down);
		m_system_leftThruster.setEmitingState(false);
	}
	if (!m_system_rightThruster.isLinked() && SceneItem::isLinked()) {
		m_system_rightThruster.link(SceneItem::getScene());
		m_system_rightThruster.loadPreset("jetpackThruster");
		m_system_rightThruster.lookTo(float3::Down);
		m_system_rightThruster.setEmitingState(false);
	}
	if (!m_system_leftThrusterDash.isLinked() && SceneItem::isLinked()) {
		m_system_leftThrusterDash.link(SceneItem::getScene());
		m_system_leftThrusterDash.loadPreset("jetpackThrusterDash");
		m_system_leftThrusterDash.lookTo(float3::Down);
	}
	if (!m_system_rightThrusterDash.isLinked() && SceneItem::isLinked()) {
		m_system_rightThrusterDash.link(SceneItem::getScene());
		m_system_rightThrusterDash.loadPreset("jetpackThrusterDash");
		m_system_rightThrusterDash.lookTo(float3::Down);
	}

	if (m_active) {
		bool mayUse = (m_charge > 0);
		if (mayUse && Controls::controlDown(Controls::JUMP)) {
			m_charge = max(m_charge - (float)dt, 0.f);

			/*if (m_halfFuelWarningReady && m_charge / m_maxCharge <= m_fuelWarningPercentage)
			{
				m_halfFuelWarning.play();
				m_halfFuelWarningReady = false;
			}*/

			/*if (!m_lowFuelAlarm.isPlaying() && m_charge / m_maxCharge <= m_lowFuelPercentage)
			{
				m_lowFuelAlarm.play();
			}*/

			if (!m_lowFuelSputtering.isPlaying() && m_charge / m_maxCharge <= m_fuelSputteringPercentage)
			{
				m_lowFuelSputtering.setTimeOffset(RandomFloat(0.0f, 5.0f));
				m_lowFuelSputtering.play(true);
			}

			{ // set thruster pitch
				float pitchFactor = pow(1.f - m_charge / m_maxCharge, 10.f); // full charge to empty charge: 0 -> 1
				float pitch = Lerp<float>(1.f, 0.5f, pitchFactor);

				float volumFactor = pow(1.f - m_charge / m_maxCharge, 10.f);
				float volum = Lerp<float>(1.f, 0.5f, volumFactor);

				m_jetpackThrusterSound.setVolume(volum);
				m_jetpackThrusterSound.setPitch(pitch);

				if (m_lowFuelSputtering.isPlaying())
				{
					m_lowFuelSputtering.setPitch(pitch);
				}
			}

			float velY = getController().getVelocity().y;
			if (velY < m_desiredVelY)
				getController().addForce(float3::Up * m_force * (float)dt);
		}
		else {
			// stopped using thruster
			m_active = false;
			m_chargeDelayTimer = m_chargeDelayDuration;
			m_jetpackThrusterSound.stop(); 
			m_lowFuelSputtering.stop();
			//m_lowFuelAlarm.stop();
			m_system_leftThruster.setEmitingState(false);
			m_system_rightThruster.setEmitingState(false);
			getPlayerState().syncJetpackThruster(false);
		}
	}
	else {
		m_chargeDelayTimer = max(m_chargeDelayTimer - (float)dt, 0.f);
	}

	/*if (m_charge / m_maxCharge > 0.5f)
	{
		m_halfFuelWarningReady = true;
	}*/

	if (!m_active && m_chargeDelayTimer == 0.f) {
		float rechargeFrameStep = (m_maxCharge * (float)dt) / m_rechargeDuration;
		m_charge = min(m_charge + rechargeFrameStep, m_maxCharge);
	}

	if (m_dashTimer > 0) {
		m_dashTimer = max(m_dashTimer - (float)dt, 0.f);
		getController().setVelocity(m_dashForceDir * Lerp<float>(1.f, 0.5f, 1.f - m_dashTimer / m_dashDuration));
	}

	{ // Particle system update
		float3 horForward = Normalize(getForward() * float3(1, 0, 1));
		float3 horRight = getRight();
		float3 horUp = float3::Up;
		float4x4 objectMat(horRight, horUp, horForward);
		const float3 thrusterLocalOffsetLeft(-0.1f, -0.1f, -0.1f);
		const float3 thrusterLocalOffsetRight(0.1f, -0.1f, -0.1f);
		const float3 thrusterOffsetLeft = float3::Transform(thrusterLocalOffsetLeft, objectMat);
		const float3 thrusterOffsetRight = float3::Transform(thrusterLocalOffsetRight, objectMat);
		m_system_leftThruster.setPosition(getPosition() + thrusterOffsetLeft);
		m_system_rightThruster.setPosition(getPosition() + thrusterOffsetRight);
		m_system_leftThruster.update(dt);
		m_system_rightThruster.update(dt);
		m_system_leftThrusterDash.setPosition(getPosition() + thrusterOffsetLeft);
		m_system_rightThrusterDash.setPosition(getPosition() + thrusterOffsetRight);
		m_system_leftThrusterDash.update(dt);
		m_system_rightThrusterDash.update(dt);
	}

	{ // send JetpackChargeEvent to HUD
		JetpackChargeEvent event;
		event.percentage = m_charge / m_maxCharge;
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
		m_jetpackActivateSound.play();
		m_jetpackThrusterSound.play(true);
		m_system_leftThruster.setEmitingState(true);
		m_system_rightThruster.setEmitingState(true);
		getPlayerState().syncJetpackThruster(true);
	}
	// Dash logic
	float3 horMov = Controls::getHorizontalMovementInput();
	if (IO::keyPressed(DirectX::Keyboard::LeftShift) || Controls::controlPressed(Controls::MOVEMENT)) {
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

			// burst dash particles
			m_system_leftThrusterDash.lookTo(Normalize(-m_dashForceDir));
			m_system_leftThrusterDash.burst();
			m_system_rightThrusterDash.lookTo(Normalize(-m_dashForceDir));
			m_system_rightThrusterDash.burst();

			// play dash sound
			m_jetpackDashSound.play();

			GP::getInstance()->startLandingVibration(); //Better than nothing

			// Activate
			m_active = true;
			m_jetpackThrusterSound.play(true);
			m_system_leftThruster.setEmitingState(true);
			m_system_rightThruster.setEmitingState(true);
			getPlayerState().syncJetpackDash(Normalize(m_dashForceDir));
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

void JetpackTool::setColorAlpha(float alpha)
{
	m_jetpackMesh.setColorAlpha(alpha);
}

JetpackTool::JetpackTool(CharacterController& controller, PlayerState& playerState) :
	MovementTool(MovementToolType::Jetpack, controller, playerState)
{
	m_jetpackThrusterSound.setSound("jetpack_thruster_loop");
	m_jetpackThrusterSound.setEffects(true);

	m_jetpackActivateSound.setSound("jetpackActivate");
	m_jetpackDashSound.setSound("jetpackDash");
	//m_halfFuelWarning.setSound("halfFuel");
	//m_lowFuelAlarm.setSound("lowFuel");
	m_lowFuelSputtering.setSound("jetpack_low_fuel_sputtering");
	m_lowFuelSputtering.setVolume(1.5f);
	m_lowFuelSputtering.setEffects(true);

	m_jetpackMesh.load("jetpack.fbx");

	// update loadout quick view with info
	SupplyLoadoutQuickViewEvent event;
	event.toolType = SupplyLoadoutQuickViewEvent::MovementTool;
	event.toolName = Localization::getWString(L"ui.tools.jetpack");
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo {
		L"jetpack.svg",
			Localization::getWString(L"ui.tools.controls.jetpack.boost"),
			(int)Controls::ControlFunction::JUMP,
			Localization::getWString(L"ui.tools.controls.jetpack.boost_desc")
	});
	event.controlsInfo.push_back(SupplyLoadoutQuickViewEvent::ControlSetupInfo {
		L"jetpack.svg",
			Localization::getWString(L"ui.tools.controls.jetpack.dash"),
			(int)Controls::ControlFunction::MOVEMENT,
			Localization::getWString(L"ui.tools.controls.jetpack.dash_desc")
	});
	event.dispatch();
}