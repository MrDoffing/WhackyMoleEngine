#include "pch.h"
#include "JoyShock.h"

JoyShock::JoyShock()
{
	m_nrOfConnectedDevices = JslConnectDevices();
	m_connectedDevices = std::make_shared<int>(m_nrOfConnectedDevices);
	JslGetConnectedDeviceHandles(m_connectedDevices.get(), m_nrOfConnectedDevices);

	for (int i = 0; i < m_nrOfConnectedDevices; i++)
	{
		if (JslGetControllerType(i) == JS_TYPE_JOYCON_LEFT)
		{
			m_controllerType = ControllerType::JOY_CON;
			m_leftJoyCon = i;
		}
		else if (JslGetControllerType(i) == JS_TYPE_JOYCON_RIGHT)
		{
			m_controllerType = ControllerType::JOY_CON;
			m_rightJoyCon = i;
		}
		else if (JslGetControllerType(i) == JS_TYPE_PRO_CONTROLLER)
		{
			m_controllerType = ControllerType::SWITCH_PRO;
			m_controllerId = i;
		}
		else if (JslGetControllerType(i) == JS_TYPE_DS4)
		{
			m_controllerType = ControllerType::DS4;
			m_controllerId = i;
			JslSetLightColour(i, 0x220044);
		}
		else
		{
			m_controllerType = ControllerType::NONE;
			m_controllerId = -1;
		}
	}
}

JoyShock::~JoyShock()
{
	void JslDisconnectAndDisposeAll();
}

void JoyShock::update()
{
	if (m_controllerType != ControllerType::NONE)
	{
		JOY_SHOCK_STATE left = JslGetSimpleState(m_controllerId);
		JOY_SHOCK_STATE right = JslGetSimpleState(m_controllerId);

		if (m_leftJoyCon != -1)
			left = JslGetSimpleState(m_leftJoyCon);
		if (m_rightJoyCon != -1)
			right = JslGetSimpleState(m_rightJoyCon);

		for (int i = 0; i < GamePadButton::NR_OF_BUTTONS; i++)
		{
			m_buttonDownLastFrame[i] = m_buttonDown[i];
			m_buttonDown[i] = false;
		}

		if (right.buttons & JSMASK_S)
			m_buttonDown[GamePadButton::A] = true;
		if (right.buttons & JSMASK_E)
			m_buttonDown[GamePadButton::B] = true;
		if (right.buttons & JSMASK_N)
			m_buttonDown[GamePadButton::Y] = true;
		if (right.buttons & JSMASK_W)
			m_buttonDown[GamePadButton::X] = true;
		if (left.buttons & JSMASK_DOWN)
			m_buttonDown[GamePadButton::D_DOWN] = true;
		if (left.buttons & JSMASK_UP)
			m_buttonDown[GamePadButton::D_UP] = true;
		if (left.buttons & JSMASK_LEFT)
			m_buttonDown[GamePadButton::D_LEFT] = true;
		if (left.buttons & JSMASK_RIGHT)
			m_buttonDown[GamePadButton::D_RIGHT] = true;
		if (left.buttons & JSMASK_L)
			m_buttonDown[GamePadButton::LB] = true;
		if (right.buttons & JSMASK_R)
			m_buttonDown[GamePadButton::RB] = true;
		if (left.buttons & JSMASK_ZL)
			m_buttonDown[GamePadButton::LT] = true;
		if (right.buttons & JSMASK_ZR)
			m_buttonDown[GamePadButton::RT] = true;
		if (left.buttons & JSMASK_LCLICK)
			m_buttonDown[GamePadButton::LS] = true;
		if (right.buttons & JSMASK_RCLICK)
			m_buttonDown[GamePadButton::RS] = true;
		if (right.buttons & JSMASK_PLUS)
			m_buttonDown[GamePadButton::START] = true;
		if (left.buttons & JSMASK_MINUS)
			m_buttonDown[GamePadButton::VIEW] = true;
	}
}

bool JoyShock::buttonDown(GamePadButton button)
{
	return m_buttonDown[button];
}

bool JoyShock::buttonPressed(GamePadButton button)
{
	return m_buttonDown[button] && !m_buttonDownLastFrame[button];
}

bool JoyShock::buttonUp(GamePadButton button)
{
	return !m_buttonDown[button];
}

bool JoyShock::buttonReleased(GamePadButton button)
{
	return !m_buttonDown[button] && m_buttonDownLastFrame[button];;
}

float JoyShock::lsX()
{
	if (m_leftJoyCon != -1)
		return abs(JslGetLeftX(m_leftJoyCon)) > m_deadZone * 2.0f ? JslGetLeftX(m_leftJoyCon) : 0.0f;
	else
		return abs(JslGetLeftX(m_controllerId)) > m_deadZone ? JslGetLeftX(m_controllerId) : 0.0f;
}

float JoyShock::lsY()
{
	if (m_leftJoyCon != -1)
		return abs(JslGetLeftY(m_leftJoyCon)) > m_deadZone * 2.0f ? JslGetLeftY(m_leftJoyCon) : 0.0f;
	else
		return abs(JslGetLeftY(m_controllerId)) > m_deadZone ? JslGetLeftY(m_controllerId) : 0.0f;
}

float JoyShock::rsX()
{
	if (m_rightJoyCon != -1)
		return abs(JslGetRightX(m_rightJoyCon)) > m_deadZone * 2.0f ? JslGetRightX(m_rightJoyCon) : 0.0f;
	else
		return abs(JslGetRightX(m_controllerId)) > m_deadZone ? JslGetRightX(m_controllerId) : 0.0f;
}

float JoyShock::rsY()
{
	if (m_rightJoyCon != -1)
		return abs(JslGetRightY(m_rightJoyCon)) > m_deadZone * 2.0f ? JslGetRightY(m_rightJoyCon) : 0.0f;
	else
		return abs(JslGetRightY(m_controllerId)) > m_deadZone ? JslGetRightY(m_controllerId) : 0.0f;
}

ControllerType JoyShock::getControllerType()
{
	return m_controllerType;
}
