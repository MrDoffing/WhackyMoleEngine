#include "pch.h"
#include "DualSense.h"

DualSense::DualSense()
{
	DS5W::DeviceEnumInfo infos[16];
	unsigned int controllersCount = 0;
	DS5W::enumDevices(infos, 16, &controllersCount);
	DS5W::initDeviceContext(&infos[0], &m_dsContext);
}

DualSense::~DualSense()
{
	DS5W::freeDeviceContext(&m_dsContext);
}

void DualSense::update(double dt)
{
	DS5W::DS5InputState inState;
	if (DS5W_SUCCESS(DS5W::getDeviceInputState(&m_dsContext, &inState)))
	{
		DS5W::DS5OutputState outState;
		ZeroMemory(&outState, sizeof(DS5W::DS5OutputState));

		// Set output data
		outState.leftRumble = int(m_leftVibration * 128.0f);
		outState.rightRumble = int(m_rightVibration * 128.0f);

		if (m_digTrigger)
		{
			outState.rightTriggerEffect.effectType = DS5W::TriggerEffectType::ContinuousResitance;
			outState.rightTriggerEffect.Continuous.startPosition = 100;
			outState.rightTriggerEffect.Continuous.force = 100;

			m_digTriggerTimer += dt;
			if (m_digTriggerTimer > 0.1)
			{
				m_digTrigger = false;
				m_digTriggerTimer = 0.0;
			}
		}

		if (m_fuseTrigger)
		{
			outState.leftTriggerEffect.effectType = DS5W::TriggerEffectType::ContinuousResitance;
			outState.leftTriggerEffect.Continuous.startPosition = 100;
			outState.leftTriggerEffect.Continuous.force = 100;

			m_fuseTriggerTimer += dt;
			if (m_fuseTriggerTimer > 0.1)
			{
				m_fuseTrigger = false;
				m_fuseTriggerTimer = 0.0;
			}
		}

		for (int i = 0; i < DSButton::NR_OF_BUTTONS; i++)
		{
			m_buttonDownLastFrame[i] = m_buttonDown[i];
			m_buttonDown[i] = false;
		}

		if (inState.buttonsAndDpad & DS5W_ISTATE_BTX_CROSS)
			m_buttonDown[DSButton::CROSS] = true;
		if (inState.buttonsAndDpad & DS5W_ISTATE_BTX_CIRCLE)
			m_buttonDown[DSButton::CIRCLE] = true;
		if (inState.buttonsAndDpad & DS5W_ISTATE_BTX_TRIANGLE)
			m_buttonDown[DSButton::TRIANGLE] = true;
		if (inState.buttonsAndDpad & DS5W_ISTATE_BTX_SQUARE)
			m_buttonDown[DSButton::SQUARE] = true;
		if (inState.buttonsAndDpad & DS5W_ISTATE_DPAD_DOWN)
			m_buttonDown[DSButton::D_DOWN] = true;
		if (inState.buttonsAndDpad & DS5W_ISTATE_DPAD_UP)
			m_buttonDown[DSButton::D_UP] = true;
		if (inState.buttonsAndDpad & DS5W_ISTATE_DPAD_LEFT)
			m_buttonDown[DSButton::D_LEFT] = true;
		if (inState.buttonsAndDpad & DS5W_ISTATE_DPAD_RIGHT)
			m_buttonDown[DSButton::D_RIGHT] = true;
		if (inState.buttonsA & DS5W_ISTATE_BTN_A_LEFT_BUMPER)
			m_buttonDown[DSButton::L1] = true;
		if (inState.buttonsA & DS5W_ISTATE_BTN_A_RIGHT_BUMPER)
			m_buttonDown[DSButton::R1] = true;
		if (inState.leftTrigger > 100)
			m_buttonDown[DSButton::L2] = true;
		if (inState.rightTrigger > 100)
			m_buttonDown[DSButton::R2] = true;
		if (inState.buttonsA & DS5W_ISTATE_BTN_A_LEFT_STICK)
			m_buttonDown[DSButton::L3] = true;
		if (inState.buttonsA & DS5W_ISTATE_BTN_A_RIGHT_STICK)
			m_buttonDown[DSButton::R3] = true;
		if (inState.buttonsA & DS5W_ISTATE_BTN_A_MENU)
			m_buttonDown[DSButton::START] = true;
		if (inState.buttonsA & DS5W_ISTATE_BTN_A_SELECT)
			m_buttonDown[DSButton::SELECT] = true;

		m_leftStickX = (float(inState.leftStick.x) + 0.5f) / 127.5f;
		m_leftStickY = (float(inState.leftStick.y) + 0.5f) / 127.5f;
		m_rightStickX = (float(inState.rightStick.x) + 0.5f) / 127.5f;
		m_rightStickY = (float(inState.rightStick.y) + 0.5f) / 127.5f;

		// Send output to the controller
		DS5W::setDeviceOutputState(&m_dsContext, &outState);
	}
}

bool DualSense::buttonDown(DSButton button)
{
	return m_buttonDown[button];
}

bool DualSense::buttonPressed(DSButton button)
{
	return m_buttonDown[button] && !m_buttonDownLastFrame[button];
}

bool DualSense::buttonUp(DSButton button)
{
	return !m_buttonDown[button];
}

bool DualSense::buttonReleased(DSButton button)
{
	return !m_buttonDown[button] && m_buttonDownLastFrame[button];
}

float DualSense::lsX()
{
	return abs(m_leftStickX) > m_deadZone ? m_leftStickX : 0.0f;
}

float DualSense::lsY()
{
	return abs(m_leftStickY) > m_deadZone ? m_leftStickY : 0.0f;
}

float DualSense::rsX()
{
	return abs(m_rightStickX) > m_deadZone ? m_rightStickX : 0.0f;
}

float DualSense::rsY()
{
	return abs(m_rightStickY) > m_deadZone ? m_rightStickY : 0.0f;
}

void DualSense::setVibration(float left, float right)
{
	m_leftVibration = left;
	m_rightVibration = right;
}

void DualSense::digTrigger()
{
	m_digTrigger = true;
}

void DualSense::fuseTrigger()
{
	m_fuseTrigger = true;
}
