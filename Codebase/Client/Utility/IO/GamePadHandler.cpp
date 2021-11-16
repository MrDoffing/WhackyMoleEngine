#include "pch.h"
#include "GamePadHandler.h"
#include "IOHandler.h"

GP GP::m_this;

GP::GP()
{
	m_gamePadState = DirectX::GamePad::State();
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
	m_gamePadState = m_gamePad->GetState(0);

	if (m_gamePadState.IsConnected())
	{
		m_gamePadTracker.Update(m_gamePadState);

		if (m_grappleVibration)
			m_gamePad->SetVibration(0, 0.0f, 0.2f);
		else
			m_gamePad->SetVibration(0, 0.0f, 0.0f);

		if (m_digVibration)
		{
			m_gamePad->SetVibration(0, 0.4f, 0.4f);
			if (m_digVibrationTimer > 0.2)
			{
				m_digVibration = false;
				m_digVibrationTimer = 0.0;
				m_gamePad->SetVibration(0, 0.0f, 0.0f);
			}
			m_digVibrationTimer += dt;
		}

		if (m_mineralVibration)
		{
			m_gamePad->SetVibration(0, 0.0f, 0.8f);
			if (m_mineralVibrationTimer > 0.1)
			{
				m_mineralVibration = false;
				m_mineralVibrationTimer = 0.0;
				m_gamePad->SetVibration(0, 0.0f, 0.0f);
			}
			m_mineralVibrationTimer += dt;
		}

		if (m_bombVibration)
		{
			m_gamePad->SetVibration(0, 0.8f, 0.2f);
			if (m_bombVibrationTimer > 0.5)
			{
				m_bombVibration = false;
				m_bombVibrationTimer = 0.0;
				m_gamePad->SetVibration(0, 0.0f, 0.0f);
			}
			m_bombVibrationTimer += dt;
		}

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
}

bool GP::gamePadPressed(GP::GamePadButton button)
{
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

bool GP::gamePadReleased(GP::GamePadButton button)
{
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

bool GP::gamePadDown(GP::GamePadButton button)
{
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

bool GP::gamePadUp(GP::GamePadButton button)
{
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

void GP::startDigVibration()
{
	m_digVibration = true;
}

void GP::startMineralVibration()
{
	m_mineralVibration = true;
}

void GP::startBombVibration()
{
	m_bombVibration = true;
}

void GP::startGrappleVibration()
{
	m_grappleVibration = true;
}

void GP::stopGrappleVibration()
{
	m_grappleVibration = false;
}
