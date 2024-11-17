#include "pch.h"
#include "GamePadHandler.h"
#include "IOHandler.h"
#include "Controls.h"

GP GP::m_this;

GP::GP()
{
	m_gamePadState = DirectX::GamePad::State();
}

void GP::updateVibrations(double dt)
{
	if (m_grappleVibration)
	{
		m_gamePad->SetVibration(m_playerNumber, m_grappleHeavy * m_vibrationIntensity, m_grappleLight * m_vibrationIntensity);
		m_dualSenseController->setVibration(m_grappleHeavy * m_vibrationIntensity, m_grappleLight * m_vibrationIntensity);
	}
	else
	{
		m_gamePad->SetVibration(m_playerNumber, 0.0f, 0.0f);
		m_dualSenseController->setVibration(0.0f, 0.0f);
	}

	if (m_landingVibration)
	{
		m_gamePad->SetVibration(m_playerNumber, m_landingHeavy * m_vibrationIntensity, m_landingLight * m_vibrationIntensity);
		m_dualSenseController->setVibration(m_landingHeavy * m_vibrationIntensity, m_landingLight * m_vibrationIntensity);
		if (m_landingVibrationTimer > m_landingDuration)
		{
			m_landingVibration = false;
			m_landingVibrationTimer = 0.0;
			m_gamePad->SetVibration(m_playerNumber, 0.0f, 0.0f);
			m_dualSenseController->setVibration(0.0f, 0.0f);
		}
		m_landingVibrationTimer += dt;
	}

	if (m_digVibration)
	{
		m_gamePad->SetVibration(m_playerNumber, m_digHeavy * m_vibrationIntensity, m_digLight * m_vibrationIntensity);
		m_dualSenseController->setVibration(m_digHeavy * m_vibrationIntensity, m_digLight * m_vibrationIntensity);
		if (m_digVibrationTimer > m_digDuration)
		{
			m_digVibration = false;
			m_digVibrationTimer = 0.0;
			m_gamePad->SetVibration(m_playerNumber, 0.0f, 0.0f);
			m_dualSenseController->setVibration(0.0f, 0.0f);
		}
		m_digVibrationTimer += dt;
	}

	if (m_mineralVibration)
	{
		m_gamePad->SetVibration(m_playerNumber, m_mineralHitHeavy * m_vibrationIntensity, m_mineralHitLight * m_vibrationIntensity);
		m_dualSenseController->setVibration(m_mineralHitHeavy * m_vibrationIntensity, m_mineralHitLight * m_vibrationIntensity);
		if (m_mineralVibrationTimer > m_mineralHitDuration)
		{
			m_mineralVibration = false;
			m_mineralVibrationTimer = 0.0;
			m_gamePad->SetVibration(m_playerNumber, 0.0f, 0.0f);
			m_dualSenseController->setVibration(0.0f, 0.0f);
		}
		m_mineralVibrationTimer += dt;
	}

	if (m_bombFuseVibration)
	{
		m_gamePad->SetVibration(m_playerNumber, m_bombFuseHeavy * m_vibrationIntensity, m_bombFuseLight * m_vibrationIntensity);
		m_dualSenseController->setVibration(m_bombFuseHeavy * m_vibrationIntensity, m_bombFuseLight * m_vibrationIntensity);
		if (m_bombFuseVibrationTimer > m_bombFuseDuration)
		{
			m_bombFuseVibration = false;
			m_bombFuseVibrationTimer = 0.0;
			m_gamePad->SetVibration(m_playerNumber, 0.0f, 0.0f);
			m_dualSenseController->setVibration(0.0f, 0.0f);
		}
		m_bombFuseVibrationTimer += dt;
	}

	if (m_bombVibration)
	{
		m_gamePad->SetVibration(m_playerNumber, m_bombHeavy * m_vibrationIntensity, m_bombLight * m_vibrationIntensity);
		m_dualSenseController->setVibration(m_bombHeavy * m_vibrationIntensity, m_bombLight * m_vibrationIntensity);
		if (m_bombVibrationTimer > m_bombDuration)
		{
			m_bombVibration = false;
			m_bombVibrationTimer = 0.0;
			m_gamePad->SetVibration(m_playerNumber, 0.0f, 0.0f);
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
	//Xbox
	m_gamePad = std::make_unique<DirectX::GamePad>(DirectX::GamePad());

	//Switch/DS4
	m_joyShockController = std::make_unique<JoyShock>();

	//DS5
	m_dualSenseController = std::make_unique<DualSense>();

	if (m_dualSenseController->connected())
		m_controllerType = ControllerType::DS5;
	else if (!(m_joyShockController->getControllerType() == ControllerType::NONE))
		m_controllerType = m_joyShockController->getControllerType();
	else
		m_controllerType = ControllerType::XBOX;
}

void GP::update(double dt)
{
	if (IO::get()->keyDown(DirectX::Keyboard::LeftControl) && IO::get()->keyDown(DirectX::Keyboard::RightControl))
	{
		//Very stupid local multiplayer support
		if (IO::get()->keyPressed(DirectX::Keyboard::D1))
			m_playerNumber = 0;
		else if (IO::get()->keyPressed(DirectX::Keyboard::D2))
			m_playerNumber = 1;
		else if (IO::get()->keyPressed(DirectX::Keyboard::D3))
			m_playerNumber = 2;
		else if (IO::get()->keyPressed(DirectX::Keyboard::D4))
			m_playerNumber = 3;
	}

	if (m_controllerType == ControllerType::DS5)
		m_dualSenseController->update(dt);
	else if (m_controllerType == ControllerType::DS4 || m_controllerType == ControllerType::JOY_CON || m_controllerType == ControllerType::SWITCH_PRO)
		m_joyShockController->update();
	else
	{
		m_gamePadState = m_gamePad->GetState(m_playerNumber);
		if (m_gamePadState.IsConnected())
		{
			m_gamePadTracker.Update(m_gamePadState);

			if (Controls::usingGamePad())
				m_controllerType = ControllerType::XBOX;
		}
	}

	if (Controls::usingGamePad())
		updateVibrations(dt);

	//Control cursor with gamepad
	/*m_mouseUpdateCounter += float(dt);
	if (m_mouseUpdateCounter > m_mouseUpdateInterval && IO::get()->getMouseMode() == DirectX::Mouse::MODE_ABSOLUTE)
	{
		float cursorSpeed = 1000.0f * m_mouseUpdateCounter;
		POINT cursorPos;
		GetCursorPos(&cursorPos);
		SetCursorPos(cursorPos.x + int(leftStickX() * cursorSpeed), cursorPos.y + int(leftStickY() * -cursorSpeed));
		m_mouseUpdateCounter = 0.0f;
	}*/

	if (gamePadPressed(GamePadButton::A) || gamePadPressed(GamePadButton::B) || gamePadPressed(GamePadButton::X) || gamePadPressed(GamePadButton::Y))
	{
		Controls::setUsingGamePad(true);
	}
}

bool GP::gamePadPressed(GamePadButton button)
{
	if (m_dualSenseController->buttonPressed(button))
		return true;

	if (m_joyShockController->buttonPressed(button))
		return true;

	switch (button)
	{
	case A:
		return (m_gamePadTracker.a == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case B:
		return (m_gamePadTracker.b == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case X:
		return (m_gamePadTracker.x == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case Y:
		return (m_gamePadTracker.y == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case D_LEFT:
		return (m_gamePadTracker.dpadLeft == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case D_RIGHT:
		return (m_gamePadTracker.dpadRight == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case D_UP:
		return (m_gamePadTracker.dpadUp == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case D_DOWN:
		return (m_gamePadTracker.dpadDown == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case LB:
		return (m_gamePadTracker.leftShoulder == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case RB:
		return (m_gamePadTracker.rightShoulder == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case LT:
		return (m_gamePadTracker.leftTrigger == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case RT:
		return (m_gamePadTracker.rightTrigger == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case LS:
		return (m_gamePadTracker.leftStick == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case RS:
		return (m_gamePadTracker.rightStick == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case START:
		return (m_gamePadTracker.start == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case VIEW:
		return (m_gamePadTracker.view == DirectX::GamePad::ButtonStateTracker::PRESSED);
	default:
		return false;
	}
	return false;
}

bool GP::gamePadReleased(GamePadButton button)
{
	if (m_dualSenseController->buttonReleased(button))
		return true;

	if (m_joyShockController->buttonReleased(button))
		return true;

	switch (button)
	{
	case A:
		return (m_gamePadTracker.a == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case B:
		return (m_gamePadTracker.b == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case X:
		return (m_gamePadTracker.x == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case Y:
		return (m_gamePadTracker.y == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case D_LEFT:
		return (m_gamePadTracker.dpadLeft == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case D_RIGHT:
		return (m_gamePadTracker.dpadRight == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case D_UP:
		return (m_gamePadTracker.dpadUp == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case D_DOWN:
		return (m_gamePadTracker.dpadDown == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case LB:
		return (m_gamePadTracker.leftShoulder == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case RB:
		return (m_gamePadTracker.rightShoulder == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case LT:
		return (m_gamePadTracker.leftTrigger == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case RT:
		return (m_gamePadTracker.rightTrigger == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case LS:
		return (m_gamePadTracker.leftStick == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case RS:
		return (m_gamePadTracker.rightStick == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case START:
		return (m_gamePadTracker.start == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case VIEW:
		return (m_gamePadTracker.view == DirectX::GamePad::ButtonStateTracker::RELEASED);
	default:
		return false;
	}
	return false;
}

bool GP::gamePadDown(GamePadButton button)
{
	if (m_dualSenseController->buttonDown(button))
		return true;

	if (m_joyShockController->buttonDown(button))
		return true;

	switch (button)
	{
	case A:
		return (m_gamePadTracker.a == DirectX::GamePad::ButtonStateTracker::HELD);
	case B:
		return (m_gamePadTracker.b == DirectX::GamePad::ButtonStateTracker::HELD);
	case X:
		return (m_gamePadTracker.x == DirectX::GamePad::ButtonStateTracker::HELD);
	case Y:
		return (m_gamePadTracker.y == DirectX::GamePad::ButtonStateTracker::HELD);
	case D_LEFT:
		return (m_gamePadTracker.dpadLeft == DirectX::GamePad::ButtonStateTracker::HELD);
	case D_RIGHT:
		return (m_gamePadTracker.dpadRight == DirectX::GamePad::ButtonStateTracker::HELD);
	case D_UP:
		return (m_gamePadTracker.dpadUp == DirectX::GamePad::ButtonStateTracker::HELD);
	case D_DOWN:
		return (m_gamePadTracker.dpadDown == DirectX::GamePad::ButtonStateTracker::HELD);
	case LB:
		return (m_gamePadTracker.leftShoulder == DirectX::GamePad::ButtonStateTracker::HELD);
	case RB:
		return (m_gamePadTracker.rightShoulder == DirectX::GamePad::ButtonStateTracker::HELD);
	case LT:
		return (m_gamePadTracker.leftTrigger == DirectX::GamePad::ButtonStateTracker::HELD);
	case RT:
		return (m_gamePadTracker.rightTrigger == DirectX::GamePad::ButtonStateTracker::HELD);
	case LS:
		return (m_gamePadTracker.leftStick == DirectX::GamePad::ButtonStateTracker::HELD);
	case RS:
		return (m_gamePadTracker.rightStick == DirectX::GamePad::ButtonStateTracker::HELD);
	case START:
		return (m_gamePadTracker.start == DirectX::GamePad::ButtonStateTracker::HELD);
	case VIEW:
		return (m_gamePadTracker.view == DirectX::GamePad::ButtonStateTracker::HELD);
	default:
		return false;
	}
	return false;
}

bool GP::gamePadUp(GamePadButton button)
{
	if (m_dualSenseController->buttonUp(button))
		return true;

	if (m_joyShockController->buttonUp(button))
		return true;

	switch (button)
	{
	case A:
		return (m_gamePadTracker.a == DirectX::GamePad::ButtonStateTracker::UP);
	case B:
		return (m_gamePadTracker.b == DirectX::GamePad::ButtonStateTracker::UP);
	case X:
		return (m_gamePadTracker.x == DirectX::GamePad::ButtonStateTracker::UP);
	case Y:
		return (m_gamePadTracker.y == DirectX::GamePad::ButtonStateTracker::UP);
	case D_LEFT:
		return (m_gamePadTracker.dpadLeft == DirectX::GamePad::ButtonStateTracker::UP);
	case D_RIGHT:
		return (m_gamePadTracker.dpadRight == DirectX::GamePad::ButtonStateTracker::UP);
	case D_UP:
		return (m_gamePadTracker.dpadUp == DirectX::GamePad::ButtonStateTracker::UP);
	case D_DOWN:
		return (m_gamePadTracker.dpadDown == DirectX::GamePad::ButtonStateTracker::UP);
	case LB:
		return (m_gamePadTracker.leftShoulder == DirectX::GamePad::ButtonStateTracker::UP);
	case RB:
		return (m_gamePadTracker.rightShoulder == DirectX::GamePad::ButtonStateTracker::UP);
	case LT:
		return (m_gamePadTracker.leftTrigger == DirectX::GamePad::ButtonStateTracker::UP);
	case RT:
		return (m_gamePadTracker.rightTrigger == DirectX::GamePad::ButtonStateTracker::UP);
	case LS:
		return (m_gamePadTracker.leftStick == DirectX::GamePad::ButtonStateTracker::UP);
	case RS:
		return (m_gamePadTracker.rightStick == DirectX::GamePad::ButtonStateTracker::UP);
	case START:
		return (m_gamePadTracker.start == DirectX::GamePad::ButtonStateTracker::UP);
	case VIEW:
		return (m_gamePadTracker.view == DirectX::GamePad::ButtonStateTracker::UP);
	default:
		return false;
	}
	return false;
}

float GP::leftStickX()
{
	if (m_controllerType == ControllerType::DS5)
		return m_dualSenseController->lsX();
	else if (m_controllerType == ControllerType::DS4 || m_controllerType == ControllerType::JOY_CON || m_controllerType == ControllerType::SWITCH_PRO)
		return m_joyShockController->lsX();
	else
		return m_gamePadState.thumbSticks.leftX;

	return 0.0f;
}

float GP::leftStickY()
{
	if (m_controllerType == ControllerType::DS5)
		return m_dualSenseController->lsY();
	else if (m_controllerType == ControllerType::DS4 || m_controllerType == ControllerType::JOY_CON || m_controllerType == ControllerType::SWITCH_PRO)
		return m_joyShockController->lsY();
	else
		return m_gamePadState.thumbSticks.leftY;

	return 0.0f;
}

float GP::rightStickX()
{
	if (m_controllerType == ControllerType::DS5)
		return m_dualSenseController->rsX();
	else if (m_controllerType == ControllerType::DS4 || m_controllerType == ControllerType::JOY_CON || m_controllerType == ControllerType::SWITCH_PRO)
		return m_joyShockController->rsX();
	else
		return m_gamePadState.thumbSticks.rightX;

	return 0.0f;
}

float GP::rightStickY()
{
	if (m_controllerType == ControllerType::DS5)
		return m_dualSenseController->rsY();
	else if (m_controllerType == ControllerType::DS4 || m_controllerType == ControllerType::JOY_CON || m_controllerType == ControllerType::SWITCH_PRO)
		return m_joyShockController->rsY();
	else
		return m_gamePadState.thumbSticks.rightY;

	return 0.0f;
}

void GP::setVibrationIntensity(float value)
{
	m_vibrationIntensity = value;
}

float GP::getVibrationIntensity()
{
	return m_vibrationIntensity;
}

void GP::setControllerSensitivity(float value)
{
	m_controllerSensitivity = value;
}

float GP::getControllerSensitivity()
{
	return m_controllerSensitivity;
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

void GP::stopAllVibrations()
{
	m_grappleVibration = false;
}

void GP::imgui_properties()
{
	switch (m_controllerType)
	{
	case XBOX:
		ImGui::Text("Using Xbox controller");
		break;
	case DS4:
		ImGui::Text("Using DS4 controller");
		break;
	case DS5:
		ImGui::Text("Using DualSense controller");
		break;
	case JOY_CON:
		ImGui::Text("Using Joy-Con controllers");
		break;
	case SWITCH_PRO:
		ImGui::Text("Using Switch Pro controller");
		break;
	case NONE:
		ImGui::Text("Using no controller");
		break;
	}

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

GamePadButton GP::checkGamePadPress()
{
	// Go through each of the mouse buttons and see if any are pressed
	for (int i = 0; i < GamePadButton::NR_OF_BUTTONS; i++)
	{
		if (m_this.gamePadPressed(GamePadButton(i)))
		{
			return GamePadButton(i);
		}
	}
	return GamePadButton::EMPTY;
}

ControllerType GP::getControllerType()
{
	return m_controllerType;
}
