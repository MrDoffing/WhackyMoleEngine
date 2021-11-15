#include "pch.h"
#include "GamePadHandler.h"
#include "ErrorLogger.h"
#include "Graphics.h"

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

void GP::update()
{
	m_gamePadState = m_gamePad->GetState(0);
	if (m_gamePadState.IsConnected())
	{
		m_gamePadTracker.Update(m_gamePadState);

		/*if (m_gamePadTracker.a == DirectX::GamePad::ButtonStateTracker::PRESSED)
			std::cout << "a\n";
		if (m_gamePadTracker.b == DirectX::GamePad::ButtonStateTracker::PRESSED)
			std::cout << "b\n";
		if (m_gamePadTracker.x == DirectX::GamePad::ButtonStateTracker::PRESSED)
			std::cout << "x\n";
		if (m_gamePadTracker.y == DirectX::GamePad::ButtonStateTracker::PRESSED)
			std::cout << "y\n";
		if (m_gamePadTracker.dpadDown == DirectX::GamePad::ButtonStateTracker::PRESSED)
			std::cout << "D-down\n";
		if (m_gamePadTracker.dpadLeft == DirectX::GamePad::ButtonStateTracker::PRESSED)
			std::cout << "D-left\n";
		if (m_gamePadTracker.dpadRight == DirectX::GamePad::ButtonStateTracker::PRESSED)
			std::cout << "D-right\n";
		if (m_gamePadTracker.dpadUp == DirectX::GamePad::ButtonStateTracker::PRESSED)
			std::cout << "D-up\n";
		if (m_gamePadTracker.leftShoulder == DirectX::GamePad::ButtonStateTracker::PRESSED)
			std::cout << "LB\n";
		if (m_gamePadTracker.rightShoulder == DirectX::GamePad::ButtonStateTracker::PRESSED)
			std::cout << "RB\n";
		if (m_gamePadTracker.leftTrigger == DirectX::GamePad::ButtonStateTracker::PRESSED)
			std::cout << "LT\n";
		if (m_gamePadTracker.rightTrigger == DirectX::GamePad::ButtonStateTracker::PRESSED)
			std::cout << "RT\n";
		if (m_gamePadTracker.start == DirectX::GamePad::ButtonStateTracker::PRESSED)
			std::cout << "start\n";
		if (m_gamePadTracker.view == DirectX::GamePad::ButtonStateTracker::PRESSED)
			std::cout << "view\n";
		if (m_gamePadTracker.leftStick == DirectX::GamePad::ButtonStateTracker::PRESSED)
			std::cout << "LS\n";
		if (m_gamePadTracker.rightStick == DirectX::GamePad::ButtonStateTracker::PRESSED)
			std::cout << "RS\n";*/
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
	case Dleft:
		return (m_gamePadTracker.dpadLeft == DirectX::GamePad::ButtonStateTracker::PRESSED ||
			m_gamePadTracker.leftStickLeft == DirectX::GamePad::ButtonStateTracker::PRESSED); //Temporary until proper analog movement
	case Dright:
		return (m_gamePadTracker.dpadRight == DirectX::GamePad::ButtonStateTracker::PRESSED ||
			m_gamePadTracker.leftStickRight == DirectX::GamePad::ButtonStateTracker::PRESSED); //Temporary until proper analog movement
	case Dup:
		return (m_gamePadTracker.dpadUp == DirectX::GamePad::ButtonStateTracker::PRESSED ||
			m_gamePadTracker.leftStickUp == DirectX::GamePad::ButtonStateTracker::PRESSED); //Temporary until proper analog movement
	case Ddown:
		return (m_gamePadTracker.dpadDown == DirectX::GamePad::ButtonStateTracker::PRESSED ||
			m_gamePadTracker.leftStickDown == DirectX::GamePad::ButtonStateTracker::PRESSED); //Temporary until proper analog movement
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
	case Dleft:
		return (m_gamePadTracker.dpadLeft == DirectX::GamePad::ButtonStateTracker::RELEASED ||
			m_gamePadTracker.leftStickLeft == DirectX::GamePad::ButtonStateTracker::RELEASED); //Temporary until proper analog movement
	case Dright:
		return (m_gamePadTracker.dpadRight == DirectX::GamePad::ButtonStateTracker::RELEASED ||
			m_gamePadTracker.leftStickRight == DirectX::GamePad::ButtonStateTracker::RELEASED); //Temporary until proper analog movement
	case Dup:
		return (m_gamePadTracker.dpadUp == DirectX::GamePad::ButtonStateTracker::RELEASED ||
			m_gamePadTracker.leftStickUp == DirectX::GamePad::ButtonStateTracker::RELEASED); //Temporary until proper analog movement
	case Ddown:
		return (m_gamePadTracker.dpadDown == DirectX::GamePad::ButtonStateTracker::RELEASED ||
			m_gamePadTracker.leftStickDown == DirectX::GamePad::ButtonStateTracker::RELEASED); //Temporary until proper analog movement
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
	case Dleft:
		return (m_gamePadTracker.dpadLeft == DirectX::GamePad::ButtonStateTracker::HELD ||
			m_gamePadTracker.leftStickLeft == DirectX::GamePad::ButtonStateTracker::HELD); //Temporary until proper analog movement
	case Dright:
		return (m_gamePadTracker.dpadRight == DirectX::GamePad::ButtonStateTracker::HELD ||
			m_gamePadTracker.leftStickRight == DirectX::GamePad::ButtonStateTracker::HELD); //Temporary until proper analog movement
	case Dup:
		return (m_gamePadTracker.dpadUp == DirectX::GamePad::ButtonStateTracker::HELD ||
			m_gamePadTracker.leftStickUp == DirectX::GamePad::ButtonStateTracker::HELD); //Temporary until proper analog movement
	case Ddown:
		return (m_gamePadTracker.dpadDown == DirectX::GamePad::ButtonStateTracker::HELD ||
			m_gamePadTracker.leftStickDown == DirectX::GamePad::ButtonStateTracker::HELD); //Temporary until proper analog movement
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
	case Dleft:
		return (m_gamePadTracker.dpadLeft == DirectX::GamePad::ButtonStateTracker::UP ||
			m_gamePadTracker.leftStickLeft == DirectX::GamePad::ButtonStateTracker::UP); //Temporary until proper analog movement
	case Dright:
		return (m_gamePadTracker.dpadRight == DirectX::GamePad::ButtonStateTracker::UP ||
			m_gamePadTracker.leftStickRight == DirectX::GamePad::ButtonStateTracker::UP); //Temporary until proper analog movement
	case Dup:
		return (m_gamePadTracker.dpadUp == DirectX::GamePad::ButtonStateTracker::UP ||
			m_gamePadTracker.leftStickUp == DirectX::GamePad::ButtonStateTracker::UP); //Temporary until proper analog movement
	case Ddown:
		return (m_gamePadTracker.dpadDown == DirectX::GamePad::ButtonStateTracker::UP ||
			m_gamePadTracker.leftStickDown == DirectX::GamePad::ButtonStateTracker::UP); //Temporary until proper analog movement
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
