#include "pch.h"
#include "GamePadHandler.h"
#include "IOHandler.h"
#include "Controls.h"

GP GP::m_this;

GP::GP()
{
	m_gamePadState = DirectX::GamePad::State();
	m_dualSenseController = std::make_unique<DualSense>();
}

void GP::updateVibrations(double dt)
{
	if (m_grappleVibration)
	{
		m_gamePad->SetVibration(0, m_grappleHeavy, m_grappleLight);
		m_dualSenseController->setVibration(m_grappleHeavy, m_grappleLight);
	}
	else
	{
		m_gamePad->SetVibration(0, 0.0f, 0.0f);
		m_dualSenseController->setVibration(0.0f, 0.0f);
	}

	if (m_landingVibration)
	{
		m_gamePad->SetVibration(0, m_landingHeavy, m_landingLight);
		m_dualSenseController->setVibration(m_landingHeavy, m_landingLight);
		if (m_landingVibrationTimer > m_landingDuration)
		{
			m_landingVibration = false;
			m_landingVibrationTimer = 0.0;
			m_gamePad->SetVibration(0, 0.0f, 0.0f);
			m_dualSenseController->setVibration(0.0f, 0.0f);
		}
		m_landingVibrationTimer += dt;
	}

	if (m_digVibration)
	{
		m_gamePad->SetVibration(0, m_digHeavy, m_digLight);
		m_dualSenseController->setVibration(m_digHeavy, m_digLight);
		if (m_digVibrationTimer > m_digDuration)
		{
			m_digVibration = false;
			m_digVibrationTimer = 0.0;
			m_gamePad->SetVibration(0, 0.0f, 0.0f);
			m_dualSenseController->setVibration(0.0f, 0.0f);
		}
		m_digVibrationTimer += dt;
	}

	if (m_mineralVibration)
	{
		m_gamePad->SetVibration(0, m_mineralHitHeavy, m_mineralHitLight);
		m_dualSenseController->setVibration(m_mineralHitHeavy, m_mineralHitLight);
		if (m_mineralVibrationTimer > m_mineralHitDuration)
		{
			m_mineralVibration = false;
			m_mineralVibrationTimer = 0.0;
			m_gamePad->SetVibration(0, 0.0f, 0.0f);
			m_dualSenseController->setVibration(0.0f, 0.0f);
		}
		m_mineralVibrationTimer += dt;
	}

	if (m_bombFuseVibration)
	{
		m_gamePad->SetVibration(0, m_bombFuseHeavy, m_bombFuseLight);
		m_dualSenseController->setVibration(m_bombFuseHeavy, m_bombFuseLight);
		if (m_bombFuseVibrationTimer > m_bombFuseDuration)
		{
			m_bombFuseVibration = false;
			m_bombFuseVibrationTimer = 0.0;
			m_gamePad->SetVibration(0, 0.0f, 0.0f);
			m_dualSenseController->setVibration(0.0f, 0.0f);
		}
		m_bombFuseVibrationTimer += dt;
	}

	if (m_bombVibration)
	{
		m_gamePad->SetVibration(0, m_bombHeavy, m_bombLight);
		m_dualSenseController->setVibration(m_bombHeavy, m_bombLight);
		if (m_bombVibrationTimer > m_bombDuration)
		{
			m_bombVibration = false;
			m_bombVibrationTimer = 0.0;
			m_gamePad->SetVibration(0, 0.0f, 0.0f);
			m_dualSenseController->setVibration(0.0f, 0.0f);
		}
		m_bombVibrationTimer += dt;
	}
}

GP* GP::getInstance()
{
	return &m_this;
}

void GP::initialize()
{
	//Gamepad
	m_gamePad = std::make_unique<DirectX::GamePad>(DirectX::GamePad());
}

void GP::update(double dt)
{
	m_dualSenseController->update(dt);

	m_gamePadState = m_gamePad->GetState(0);
	if (m_gamePadState.IsConnected())
	{
		m_gamePadTracker.Update(m_gamePadState);
	}

	if (Controls::usingGamePad())
		updateVibrations(dt);

	//Control cursor with gamepad
	m_mouseUpdateCounter += float(dt);
	if (m_mouseUpdateCounter > m_mouseUpdateInterval && IO::get()->getMouseMode() == DirectX::Mouse::MODE_ABSOLUTE)
	{
		float cursorSpeed = 1000.0f * m_mouseUpdateCounter;
		POINT cursorPos;
		GetCursorPos(&cursorPos);
		SetCursorPos(cursorPos.x + int(leftStickX() * cursorSpeed), cursorPos.y + int(leftStickY() * -cursorSpeed));
		m_mouseUpdateCounter = 0.0f;
	}
}

bool GP::gamePadPressed(GP::GamePadButton button)
{
	switch (button)
	{
	case A:
		return (m_gamePadTracker.a == DirectX::GamePad::ButtonStateTracker::PRESSED) || m_dualSenseController->buttonPressed(DualSense::CROSS);
	case B:
		return (m_gamePadTracker.b == DirectX::GamePad::ButtonStateTracker::PRESSED) || m_dualSenseController->buttonPressed(DualSense::CIRCLE);
	case X:
		return (m_gamePadTracker.x == DirectX::GamePad::ButtonStateTracker::PRESSED) || m_dualSenseController->buttonPressed(DualSense::SQUARE);
	case Y:
		return (m_gamePadTracker.y == DirectX::GamePad::ButtonStateTracker::PRESSED) || m_dualSenseController->buttonPressed(DualSense::TRIANGLE);
	case D_LEFT:
		return (m_gamePadTracker.dpadLeft == DirectX::GamePad::ButtonStateTracker::PRESSED) || m_dualSenseController->buttonPressed(DualSense::D_LEFT);
	case D_RIGHT:
		return (m_gamePadTracker.dpadRight == DirectX::GamePad::ButtonStateTracker::PRESSED) || m_dualSenseController->buttonPressed(DualSense::D_RIGHT);
	case D_UP:
		return (m_gamePadTracker.dpadUp == DirectX::GamePad::ButtonStateTracker::PRESSED) || m_dualSenseController->buttonPressed(DualSense::D_UP);
	case D_DOWN:
		return (m_gamePadTracker.dpadDown == DirectX::GamePad::ButtonStateTracker::PRESSED) || m_dualSenseController->buttonPressed(DualSense::D_DOWN);
	case LB:
		return (m_gamePadTracker.leftShoulder == DirectX::GamePad::ButtonStateTracker::PRESSED) || m_dualSenseController->buttonPressed(DualSense::L1);
	case RB:
		return (m_gamePadTracker.rightShoulder == DirectX::GamePad::ButtonStateTracker::PRESSED) || m_dualSenseController->buttonPressed(DualSense::R1);
	case LT:
		return (m_gamePadTracker.leftTrigger == DirectX::GamePad::ButtonStateTracker::PRESSED) || m_dualSenseController->buttonPressed(DualSense::L2);
	case RT:
		return (m_gamePadTracker.rightTrigger == DirectX::GamePad::ButtonStateTracker::PRESSED) || m_dualSenseController->buttonPressed(DualSense::R2);
	case LS:
		return (m_gamePadTracker.leftStick == DirectX::GamePad::ButtonStateTracker::PRESSED) || m_dualSenseController->buttonPressed(DualSense::L3);
	case RS:
		return (m_gamePadTracker.rightStick == DirectX::GamePad::ButtonStateTracker::PRESSED) || m_dualSenseController->buttonPressed(DualSense::R3);
	case START:
		return (m_gamePadTracker.start == DirectX::GamePad::ButtonStateTracker::PRESSED) || m_dualSenseController->buttonPressed(DualSense::START);
	case VIEW:
		return (m_gamePadTracker.view == DirectX::GamePad::ButtonStateTracker::PRESSED) || m_dualSenseController->buttonPressed(DualSense::SELECT);
	default:
		return false;
	}
	return false;
}

bool GP::gamePadReleased(GP::GamePadButton button)
{
	switch (button)
	{
	case A:
		return (m_gamePadTracker.a == DirectX::GamePad::ButtonStateTracker::RELEASED) || m_dualSenseController->buttonReleased(DualSense::CROSS);
	case B:
		return (m_gamePadTracker.b == DirectX::GamePad::ButtonStateTracker::RELEASED) || m_dualSenseController->buttonReleased(DualSense::CIRCLE);
	case X:
		return (m_gamePadTracker.x == DirectX::GamePad::ButtonStateTracker::RELEASED) || m_dualSenseController->buttonReleased(DualSense::SQUARE);
	case Y:
		return (m_gamePadTracker.y == DirectX::GamePad::ButtonStateTracker::RELEASED) || m_dualSenseController->buttonReleased(DualSense::TRIANGLE);
	case D_LEFT:
		return (m_gamePadTracker.dpadLeft == DirectX::GamePad::ButtonStateTracker::RELEASED) || m_dualSenseController->buttonReleased(DualSense::D_LEFT);
	case D_RIGHT:
		return (m_gamePadTracker.dpadRight == DirectX::GamePad::ButtonStateTracker::RELEASED) || m_dualSenseController->buttonReleased(DualSense::D_RIGHT);
	case D_UP:
		return (m_gamePadTracker.dpadUp == DirectX::GamePad::ButtonStateTracker::RELEASED) || m_dualSenseController->buttonReleased(DualSense::D_UP);
	case D_DOWN:
		return (m_gamePadTracker.dpadDown == DirectX::GamePad::ButtonStateTracker::RELEASED) || m_dualSenseController->buttonReleased(DualSense::D_DOWN);
	case LB:
		return (m_gamePadTracker.leftShoulder == DirectX::GamePad::ButtonStateTracker::RELEASED) || m_dualSenseController->buttonReleased(DualSense::L1);
	case RB:
		return (m_gamePadTracker.rightShoulder == DirectX::GamePad::ButtonStateTracker::RELEASED) || m_dualSenseController->buttonReleased(DualSense::R1);
	case LT:
		return (m_gamePadTracker.leftTrigger == DirectX::GamePad::ButtonStateTracker::RELEASED) || m_dualSenseController->buttonReleased(DualSense::L2);
	case RT:
		return (m_gamePadTracker.rightTrigger == DirectX::GamePad::ButtonStateTracker::RELEASED) || m_dualSenseController->buttonReleased(DualSense::R2);
	case LS:
		return (m_gamePadTracker.leftStick == DirectX::GamePad::ButtonStateTracker::RELEASED) || m_dualSenseController->buttonReleased(DualSense::L3);
	case RS:
		return (m_gamePadTracker.rightStick == DirectX::GamePad::ButtonStateTracker::RELEASED) || m_dualSenseController->buttonReleased(DualSense::R3);
	case START:
		return (m_gamePadTracker.start == DirectX::GamePad::ButtonStateTracker::RELEASED) || m_dualSenseController->buttonReleased(DualSense::START);
	case VIEW:
		return (m_gamePadTracker.view == DirectX::GamePad::ButtonStateTracker::RELEASED) || m_dualSenseController->buttonReleased(DualSense::SELECT);
	default:
		return false;
	}
	return false;
}

bool GP::gamePadDown(GP::GamePadButton button)
{
	switch (button)
	{
	case A:
		return (m_gamePadTracker.a == DirectX::GamePad::ButtonStateTracker::HELD) || m_dualSenseController->buttonDown(DualSense::CROSS);
	case B:
		return (m_gamePadTracker.b == DirectX::GamePad::ButtonStateTracker::HELD) || m_dualSenseController->buttonDown(DualSense::CIRCLE);
	case X:
		return (m_gamePadTracker.x == DirectX::GamePad::ButtonStateTracker::HELD) || m_dualSenseController->buttonDown(DualSense::SQUARE);
	case Y:
		return (m_gamePadTracker.y == DirectX::GamePad::ButtonStateTracker::HELD) || m_dualSenseController->buttonDown(DualSense::TRIANGLE);
	case D_LEFT:
		return (m_gamePadTracker.dpadLeft == DirectX::GamePad::ButtonStateTracker::HELD) || m_dualSenseController->buttonDown(DualSense::D_LEFT);
	case D_RIGHT:
		return (m_gamePadTracker.dpadRight == DirectX::GamePad::ButtonStateTracker::HELD) || m_dualSenseController->buttonDown(DualSense::D_RIGHT);
	case D_UP:
		return (m_gamePadTracker.dpadUp == DirectX::GamePad::ButtonStateTracker::HELD) || m_dualSenseController->buttonDown(DualSense::D_UP);
	case D_DOWN:
		return (m_gamePadTracker.dpadDown == DirectX::GamePad::ButtonStateTracker::HELD) || m_dualSenseController->buttonDown(DualSense::D_DOWN);
	case LB:
		return (m_gamePadTracker.leftShoulder == DirectX::GamePad::ButtonStateTracker::HELD) || m_dualSenseController->buttonDown(DualSense::L1);
	case RB:
		return (m_gamePadTracker.rightShoulder == DirectX::GamePad::ButtonStateTracker::HELD) || m_dualSenseController->buttonDown(DualSense::R1);
	case LT:
		return (m_gamePadTracker.leftTrigger == DirectX::GamePad::ButtonStateTracker::HELD) || m_dualSenseController->buttonDown(DualSense::L2);
	case RT:
		return (m_gamePadTracker.rightTrigger == DirectX::GamePad::ButtonStateTracker::HELD) || m_dualSenseController->buttonDown(DualSense::R2);
	case LS:
		return (m_gamePadTracker.leftStick == DirectX::GamePad::ButtonStateTracker::HELD) || m_dualSenseController->buttonDown(DualSense::L3);
	case RS:
		return (m_gamePadTracker.rightStick == DirectX::GamePad::ButtonStateTracker::HELD) || m_dualSenseController->buttonDown(DualSense::R3);
	case START:
		return (m_gamePadTracker.start == DirectX::GamePad::ButtonStateTracker::HELD) || m_dualSenseController->buttonDown(DualSense::START);
	case VIEW:
		return (m_gamePadTracker.view == DirectX::GamePad::ButtonStateTracker::HELD) || m_dualSenseController->buttonDown(DualSense::SELECT);
	default:
		return false;
	}
	return false;
}

bool GP::gamePadUp(GP::GamePadButton button)
{
	switch (button)
	{
	case A:
		return (m_gamePadTracker.a == DirectX::GamePad::ButtonStateTracker::UP) || m_dualSenseController->buttonUp(DualSense::CROSS);
	case B:
		return (m_gamePadTracker.b == DirectX::GamePad::ButtonStateTracker::UP) || m_dualSenseController->buttonUp(DualSense::CIRCLE);
	case X:
		return (m_gamePadTracker.x == DirectX::GamePad::ButtonStateTracker::UP) || m_dualSenseController->buttonUp(DualSense::SQUARE);
	case Y:
		return (m_gamePadTracker.y == DirectX::GamePad::ButtonStateTracker::UP) || m_dualSenseController->buttonUp(DualSense::TRIANGLE);
	case D_LEFT:
		return (m_gamePadTracker.dpadLeft == DirectX::GamePad::ButtonStateTracker::UP) || m_dualSenseController->buttonUp(DualSense::D_LEFT);
	case D_RIGHT:
		return (m_gamePadTracker.dpadRight == DirectX::GamePad::ButtonStateTracker::UP) || m_dualSenseController->buttonUp(DualSense::D_RIGHT);
	case D_UP:
		return (m_gamePadTracker.dpadUp == DirectX::GamePad::ButtonStateTracker::UP) || m_dualSenseController->buttonUp(DualSense::D_UP);
	case D_DOWN:
		return (m_gamePadTracker.dpadDown == DirectX::GamePad::ButtonStateTracker::UP) || m_dualSenseController->buttonUp(DualSense::D_DOWN);
	case LB:
		return (m_gamePadTracker.leftShoulder == DirectX::GamePad::ButtonStateTracker::UP) || m_dualSenseController->buttonUp(DualSense::L1);
	case RB:
		return (m_gamePadTracker.rightShoulder == DirectX::GamePad::ButtonStateTracker::UP) || m_dualSenseController->buttonUp(DualSense::R1);
	case LT:
		return (m_gamePadTracker.leftTrigger == DirectX::GamePad::ButtonStateTracker::UP) || m_dualSenseController->buttonUp(DualSense::L2);
	case RT:
		return (m_gamePadTracker.rightTrigger == DirectX::GamePad::ButtonStateTracker::UP) || m_dualSenseController->buttonUp(DualSense::R2);
	case LS:
		return (m_gamePadTracker.leftStick == DirectX::GamePad::ButtonStateTracker::UP) || m_dualSenseController->buttonUp(DualSense::L3);
	case RS:
		return (m_gamePadTracker.rightStick == DirectX::GamePad::ButtonStateTracker::UP) || m_dualSenseController->buttonUp(DualSense::R3);
	case START:
		return (m_gamePadTracker.start == DirectX::GamePad::ButtonStateTracker::UP) || m_dualSenseController->buttonUp(DualSense::START);
	case VIEW:
		return (m_gamePadTracker.view == DirectX::GamePad::ButtonStateTracker::UP) || m_dualSenseController->buttonUp(DualSense::SELECT);
	default:
		return false;
	}
	return false;
}

float GP::leftStickX()
{
	if (m_gamePadState.connected)
		return m_gamePadState.thumbSticks.leftX;
	else
		return m_dualSenseController->lsX();
}

float GP::leftStickY()
{
	if (m_gamePadState.connected)
		return m_gamePadState.thumbSticks.leftY;
	else
		return m_dualSenseController->lsY();
}

float GP::rightStickX()
{
	if (m_gamePadState.connected)
		return m_gamePadState.thumbSticks.rightX;
	else
		return m_dualSenseController->rsX();
}

float GP::rightStickY()
{
	if (m_gamePadState.connected)
		return m_gamePadState.thumbSticks.rightY;
	else
		return m_dualSenseController->rsY();
}

void GP::startDigVibration()
{
	m_digVibration = true;
	m_dualSenseController->digTrigger();
}

void GP::startMineralVibration()
{
	m_mineralVibration = true;
	m_dualSenseController->digTrigger();
}

void GP::startBombVibration(float distance)
{
	float radiusLimit = 3.0f;
	if (distance < radiusLimit)
	{
		m_bombHeavy = max(0.1f, 1.0f * (radiusLimit - distance) / radiusLimit);
		m_bombLight = max(0.1f, 0.5f * (radiusLimit - distance) / radiusLimit);
		m_bombVibration = true;
	}
}

void GP::startBombFuseVibration()
{
	m_bombFuseVibration = true;
	m_dualSenseController->fuseTrigger();
}

void GP::startLandingVibration()
{
	m_landingVibration = true;
}

void GP::startGrappleVibration()
{
	m_grappleVibration = true;
}

void GP::stopGrappleVibration()
{
	m_grappleVibration = false;
}

void GP::imgui_properties()
{
	ImGui::Text("Grapple vibration: ");
	ImGui::SliderFloat("Grapple Light", &m_grappleLight, 0.0f, 1.0f, "%.01f");
	ImGui::SliderFloat("Grapple Heavy", &m_grappleHeavy, 0.0f, 1.0f, "%.01f");

	ImGui::Text("Dig vibration: ");
	ImGui::SliderFloat("Dig Light", &m_digLight, 0.0f, 1.0f, "%.01f");
	ImGui::SliderFloat("Dig Heavy", &m_digHeavy, 0.0f, 1.0f, "%.01f");
	ImGui::SliderFloat("Dig Duration", &m_digDuration, 0.0f, 1.0f, "%.01f");

	ImGui::Text("Mineral hit vibration: ");
	ImGui::SliderFloat("Mineral Light", &m_mineralHitLight, 0.0f, 1.0f, "%.01f");
	ImGui::SliderFloat("Mineral Heavy", &m_mineralHitHeavy, 0.0f, 1.0f, "%.01f");
	ImGui::SliderFloat("Mineral Duration", &m_mineralHitDuration, 0.0f, 1.0f, "%.01f");

	ImGui::Text("Bomb vibration (read only ATM): ");
	ImGui::SliderFloat("Bomb Light", &m_bombLight, 0.0f, 1.0f, "%.01f");
	ImGui::SliderFloat("Bomb Heavy", &m_bombHeavy, 0.0f, 1.0f, "%.01f");
	ImGui::SliderFloat("Bomb Duration", &m_bombDuration, 0.0f, 1.0f, "%.01f");

	ImGui::Text("Bomb fuse vibration: ");
	ImGui::SliderFloat("Bomb Fuse Light", &m_bombFuseLight, 0.0f, 1.0f, "%.01f");
	ImGui::SliderFloat("Bomb Fuse Heavy", &m_bombFuseHeavy, 0.0f, 1.0f, "%.01f");
	ImGui::SliderFloat("Bomb Fuse Duration", &m_bombFuseDuration, 0.0f, 1.0f, "%.01f");

	ImGui::Text("Landing vibration: ");
	ImGui::SliderFloat("Landing Light", &m_landingLight, 0.0f, 1.0f, "%.01f");
	ImGui::SliderFloat("Landing Heavy", &m_landingHeavy, 0.0f, 1.0f, "%.01f");
	ImGui::SliderFloat("Landing Duration", &m_landingDuration, 0.0f, 1.0f, "%.01f");
}

GP::GamePadButton GP::checkGamePadPress()
{
	// Go through each of the mouse buttons and see if any are pressed
	for (int i = 0; i < GP::GamePadButton::NR_OF_BUTTONS; i++)
	{
		if (m_this.gamePadPressed(GP::GamePadButton(i)))
		{
			return GP::GamePadButton(i);
		}
	}
	return GP::GamePadButton(-1);
}
