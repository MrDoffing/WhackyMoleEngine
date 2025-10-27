#include "pch.h"
#include "GamePadHandler.h"
#include "IOHandler.h"
#include "Controls.h"

GP GP::m_this;

GP::GP()
{
	m_gamePadState = DirectX::GamePad::State();
}

void GP::updateVibrations(float dt)
{
	if (m_grappleVibration)
		m_gamePad->SetVibration(m_playerNumber, m_grappleHeavy * m_vibrationIntensity, m_grappleLight * m_vibrationIntensity);

	else
		m_gamePad->SetVibration(m_playerNumber, 0.0f, 0.0f);

	if (m_landingVibration)
	{
		m_gamePad->SetVibration(m_playerNumber, m_landingHeavy * m_vibrationIntensity, m_landingLight * m_vibrationIntensity);
		if (m_landingVibrationTimer > m_landingDuration)
		{
			m_landingVibration = false;
			m_landingVibrationTimer = 0.0;
			m_gamePad->SetVibration(m_playerNumber, 0.0f, 0.0f);
		}
		m_landingVibrationTimer += dt;
	}

	if (m_digVibration)
	{
		m_gamePad->SetVibration(m_playerNumber, m_digHeavy * m_vibrationIntensity, m_digLight * m_vibrationIntensity);
		if (m_digVibrationTimer > m_digDuration)
		{
			m_digVibration = false;
			m_digVibrationTimer = 0.0;
			m_gamePad->SetVibration(m_playerNumber, 0.0f, 0.0f);
		}
		m_digVibrationTimer += dt;
	}

	if (m_mineralVibration)
	{
		m_gamePad->SetVibration(m_playerNumber, m_mineralHitHeavy * m_vibrationIntensity, m_mineralHitLight * m_vibrationIntensity);
		if (m_mineralVibrationTimer > m_mineralHitDuration)
		{
			m_mineralVibration = false;
			m_mineralVibrationTimer = 0.0;
			m_gamePad->SetVibration(m_playerNumber, 0.0f, 0.0f);
		}
		m_mineralVibrationTimer += dt;
	}

	if (m_bombFuseVibration)
	{
		m_gamePad->SetVibration(m_playerNumber, m_bombFuseHeavy * m_vibrationIntensity, m_bombFuseLight * m_vibrationIntensity);
		if (m_bombFuseVibrationTimer > m_bombFuseDuration)
		{
			m_bombFuseVibration = false;
			m_bombFuseVibrationTimer = 0.0;
			m_gamePad->SetVibration(m_playerNumber, 0.0f, 0.0f);
		}
		m_bombFuseVibrationTimer += dt;
	}

	if (m_bombVibration)
	{
		m_gamePad->SetVibration(m_playerNumber, m_bombHeavy * m_vibrationIntensity, m_bombLight * m_vibrationIntensity);
		if (m_bombVibrationTimer > m_bombDuration)
		{
			m_bombVibration = false;
			m_bombVibrationTimer = 0.0;
			m_gamePad->SetVibration(m_playerNumber, 0.0f, 0.0f);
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
	m_controllerType = ControllerType::XBOX;
}

void GP::update(float dt)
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


	m_gamePadState = m_gamePad->GetState(m_playerNumber);
	if (m_gamePadState.IsConnected())
	{
		m_gamePadTracker.Update(m_gamePadState);

		if (Controls::usingGamePad())
			m_controllerType = ControllerType::XBOX;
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
	switch (button)
	{
	case GamePadButton::A:
		return (m_gamePadTracker.a == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case GamePadButton::B:
		return (m_gamePadTracker.b == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case GamePadButton::X:
		return (m_gamePadTracker.x == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case GamePadButton::Y:
		return (m_gamePadTracker.y == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case GamePadButton::D_LEFT:
		return (m_gamePadTracker.dpadLeft == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case GamePadButton::D_RIGHT:
		return (m_gamePadTracker.dpadRight == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case GamePadButton::D_UP:
		return (m_gamePadTracker.dpadUp == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case GamePadButton::D_DOWN:
		return (m_gamePadTracker.dpadDown == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case GamePadButton::LB:
		return (m_gamePadTracker.leftShoulder == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case GamePadButton::RB:
		return (m_gamePadTracker.rightShoulder == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case GamePadButton::LT:
		return (m_gamePadTracker.leftTrigger == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case GamePadButton::RT:
		return (m_gamePadTracker.rightTrigger == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case GamePadButton::LS:
		return (m_gamePadTracker.leftStick == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case GamePadButton::RS:
		return (m_gamePadTracker.rightStick == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case GamePadButton::START:
		return (m_gamePadTracker.start == DirectX::GamePad::ButtonStateTracker::PRESSED);
	case GamePadButton::VIEW:
		return (m_gamePadTracker.view == DirectX::GamePad::ButtonStateTracker::PRESSED);
	default:
		return false;
	}
	return false;
}

bool GP::gamePadReleased(GamePadButton button)
{
	switch (button)
	{
	case GamePadButton::A:
		return (m_gamePadTracker.a == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case GamePadButton::B:
		return (m_gamePadTracker.b == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case GamePadButton::X:
		return (m_gamePadTracker.x == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case GamePadButton::Y:
		return (m_gamePadTracker.y == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case GamePadButton::D_LEFT:
		return (m_gamePadTracker.dpadLeft == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case GamePadButton::D_RIGHT:
		return (m_gamePadTracker.dpadRight == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case GamePadButton::D_UP:
		return (m_gamePadTracker.dpadUp == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case GamePadButton::D_DOWN:
		return (m_gamePadTracker.dpadDown == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case GamePadButton::LB:
		return (m_gamePadTracker.leftShoulder == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case GamePadButton::RB:
		return (m_gamePadTracker.rightShoulder == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case GamePadButton::LT:
		return (m_gamePadTracker.leftTrigger == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case GamePadButton::RT:
		return (m_gamePadTracker.rightTrigger == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case GamePadButton::LS:
		return (m_gamePadTracker.leftStick == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case GamePadButton::RS:
		return (m_gamePadTracker.rightStick == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case GamePadButton::START:
		return (m_gamePadTracker.start == DirectX::GamePad::ButtonStateTracker::RELEASED);
	case GamePadButton::VIEW:
		return (m_gamePadTracker.view == DirectX::GamePad::ButtonStateTracker::RELEASED);
	default:
		return false;
	}
	return false;
}

bool GP::gamePadDown(GamePadButton button)
{
	switch (button)
	{
	case GamePadButton::A:
		return (m_gamePadTracker.a == DirectX::GamePad::ButtonStateTracker::HELD);
	case GamePadButton::B:
		return (m_gamePadTracker.b == DirectX::GamePad::ButtonStateTracker::HELD);
	case GamePadButton::X:
		return (m_gamePadTracker.x == DirectX::GamePad::ButtonStateTracker::HELD);
	case GamePadButton::Y:
		return (m_gamePadTracker.y == DirectX::GamePad::ButtonStateTracker::HELD);
	case GamePadButton::D_LEFT:
		return (m_gamePadTracker.dpadLeft == DirectX::GamePad::ButtonStateTracker::HELD);
	case GamePadButton::D_RIGHT:
		return (m_gamePadTracker.dpadRight == DirectX::GamePad::ButtonStateTracker::HELD);
	case GamePadButton::D_UP:
		return (m_gamePadTracker.dpadUp == DirectX::GamePad::ButtonStateTracker::HELD);
	case GamePadButton::D_DOWN:
		return (m_gamePadTracker.dpadDown == DirectX::GamePad::ButtonStateTracker::HELD);
	case GamePadButton::LB:
		return (m_gamePadTracker.leftShoulder == DirectX::GamePad::ButtonStateTracker::HELD);
	case GamePadButton::RB:
		return (m_gamePadTracker.rightShoulder == DirectX::GamePad::ButtonStateTracker::HELD);
	case GamePadButton::LT:
		return (m_gamePadTracker.leftTrigger == DirectX::GamePad::ButtonStateTracker::HELD);
	case GamePadButton::RT:
		return (m_gamePadTracker.rightTrigger == DirectX::GamePad::ButtonStateTracker::HELD);
	case GamePadButton::LS:
		return (m_gamePadTracker.leftStick == DirectX::GamePad::ButtonStateTracker::HELD);
	case GamePadButton::RS:
		return (m_gamePadTracker.rightStick == DirectX::GamePad::ButtonStateTracker::HELD);
	case GamePadButton::START:
		return (m_gamePadTracker.start == DirectX::GamePad::ButtonStateTracker::HELD);
	case GamePadButton::VIEW:
		return (m_gamePadTracker.view == DirectX::GamePad::ButtonStateTracker::HELD);
	default:
		return false;
	}
	return false;
}

bool GP::gamePadUp(GamePadButton button)
{
	switch (button)
	{
	case GamePadButton::A:
		return (m_gamePadTracker.a == DirectX::GamePad::ButtonStateTracker::UP);
	case GamePadButton::B:
		return (m_gamePadTracker.b == DirectX::GamePad::ButtonStateTracker::UP);
	case GamePadButton::X:
		return (m_gamePadTracker.x == DirectX::GamePad::ButtonStateTracker::UP);
	case GamePadButton::Y:
		return (m_gamePadTracker.y == DirectX::GamePad::ButtonStateTracker::UP);
	case GamePadButton::D_LEFT:
		return (m_gamePadTracker.dpadLeft == DirectX::GamePad::ButtonStateTracker::UP);
	case GamePadButton::D_RIGHT:
		return (m_gamePadTracker.dpadRight == DirectX::GamePad::ButtonStateTracker::UP);
	case GamePadButton::D_UP:
		return (m_gamePadTracker.dpadUp == DirectX::GamePad::ButtonStateTracker::UP);
	case GamePadButton::D_DOWN:
		return (m_gamePadTracker.dpadDown == DirectX::GamePad::ButtonStateTracker::UP);
	case GamePadButton::LB:
		return (m_gamePadTracker.leftShoulder == DirectX::GamePad::ButtonStateTracker::UP);
	case GamePadButton::RB:
		return (m_gamePadTracker.rightShoulder == DirectX::GamePad::ButtonStateTracker::UP);
	case GamePadButton::LT:
		return (m_gamePadTracker.leftTrigger == DirectX::GamePad::ButtonStateTracker::UP);
	case GamePadButton::RT:
		return (m_gamePadTracker.rightTrigger == DirectX::GamePad::ButtonStateTracker::UP);
	case GamePadButton::LS:
		return (m_gamePadTracker.leftStick == DirectX::GamePad::ButtonStateTracker::UP);
	case GamePadButton::RS:
		return (m_gamePadTracker.rightStick == DirectX::GamePad::ButtonStateTracker::UP);
	case GamePadButton::START:
		return (m_gamePadTracker.start == DirectX::GamePad::ButtonStateTracker::UP);
	case GamePadButton::VIEW:
		return (m_gamePadTracker.view == DirectX::GamePad::ButtonStateTracker::UP);
	default:
		return false;
	}
	return false;
}

float GP::leftStickX()
{
	return m_gamePadState.thumbSticks.leftX;
}

float GP::leftStickY()
{
	return m_gamePadState.thumbSticks.leftY;
}

float GP::rightStickX()
{
	return m_gamePadState.thumbSticks.rightX;
}

float GP::rightStickY()
{
	return m_gamePadState.thumbSticks.rightY;
}

bool GP::leftStickInUse()
{
	return m_gamePadState.thumbSticks.leftY != 0.0f || m_gamePadState.thumbSticks.leftX != 0.0f;
}

bool GP::rightStickInUse()
{
	return  m_gamePadState.thumbSticks.rightY != 0.0f || m_gamePadState.thumbSticks.rightX != 0.0f;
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
}

void GP::startMineralVibration()
{
	m_mineralVibration = true;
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
	case ControllerType::XBOX:
		ImGui::Text("Using Xbox controller");
		break;
	case ControllerType::DS4:
		ImGui::Text("Using DS4 controller");
		break;
	case ControllerType::DS5:
		ImGui::Text("Using DualSense controller");
		break;
	case ControllerType::JOY_CON:
		ImGui::Text("Using Joy-Con controllers");
		break;
	case ControllerType::SWITCH_PRO:
		ImGui::Text("Using Switch Pro controller");
		break;
	case ControllerType::NONE:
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
