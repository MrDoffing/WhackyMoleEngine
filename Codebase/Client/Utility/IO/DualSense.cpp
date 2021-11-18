#include "pch.h"
#include "DualSense.h"
#include "Client.h"

DualSense::DualSense()
{
	DS5W::DeviceEnumInfo infos[16];
	unsigned int controllersCount = 0;
	DS5W::enumDevices(infos, 16, &controllersCount);

	if (DS5W_SUCCESS(DS5W::initDeviceContext(&infos[0], &m_dsContext)))
		m_connected = true;
}

DualSense::~DualSense()
{
}

void DualSense::update(double dt)
{
	if (m_connected)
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

			outState.lightbar.r = uint8_t(Client::getInstance()->m_playerColor.x * 128.0f) > 40 ? uint8_t(Client::getInstance()->m_playerColor.x * 100.0f) : 0;
			outState.lightbar.g = uint8_t(Client::getInstance()->m_playerColor.y * 128.0f) > 50 ? uint8_t(Client::getInstance()->m_playerColor.y * 100.0f) : 0;
			outState.lightbar.b = uint8_t(Client::getInstance()->m_playerColor.z * 128.0f) > 60 ? uint8_t(Client::getInstance()->m_playerColor.z * 100.0f) : 0;

			for (int i = 0; i < GamePadButton::NR_OF_BUTTONS; i++)
			{
				m_buttonDownLastFrame[i] = m_buttonDown[i];
				m_buttonDown[i] = false;
			}

			if (inState.buttonsAndDpad & DS5W_ISTATE_BTX_CROSS)
				m_buttonDown[GamePadButton::A] = true;
			if (inState.buttonsAndDpad & DS5W_ISTATE_BTX_CIRCLE)
				m_buttonDown[GamePadButton::B] = true;
			if (inState.buttonsAndDpad & DS5W_ISTATE_BTX_TRIANGLE)
				m_buttonDown[GamePadButton::Y] = true;
			if (inState.buttonsAndDpad & DS5W_ISTATE_BTX_SQUARE)
				m_buttonDown[GamePadButton::X] = true;
			if (inState.buttonsAndDpad & DS5W_ISTATE_DPAD_DOWN)
				m_buttonDown[GamePadButton::D_DOWN] = true;
			if (inState.buttonsAndDpad & DS5W_ISTATE_DPAD_UP)
				m_buttonDown[GamePadButton::D_UP] = true;
			if (inState.buttonsAndDpad & DS5W_ISTATE_DPAD_LEFT)
				m_buttonDown[GamePadButton::D_LEFT] = true;
			if (inState.buttonsAndDpad & DS5W_ISTATE_DPAD_RIGHT)
				m_buttonDown[GamePadButton::D_RIGHT] = true;
			if (inState.buttonsA & DS5W_ISTATE_BTN_A_LEFT_BUMPER)
				m_buttonDown[GamePadButton::LB] = true;
			if (inState.buttonsA & DS5W_ISTATE_BTN_A_RIGHT_BUMPER)
				m_buttonDown[GamePadButton::RB] = true;
			if (inState.leftTrigger > 100)
				m_buttonDown[GamePadButton::LT] = true;
			if (inState.rightTrigger > 100)
				m_buttonDown[GamePadButton::RT] = true;
			if (inState.buttonsA & DS5W_ISTATE_BTN_A_LEFT_STICK)
				m_buttonDown[GamePadButton::LS] = true;
			if (inState.buttonsA & DS5W_ISTATE_BTN_A_RIGHT_STICK)
				m_buttonDown[GamePadButton::RS] = true;
			if (inState.buttonsA & DS5W_ISTATE_BTN_A_MENU)
				m_buttonDown[GamePadButton::START] = true;
			if (inState.buttonsA & DS5W_ISTATE_BTN_A_SELECT)
				m_buttonDown[GamePadButton::VIEW] = true;

			m_leftStickX = (float(inState.leftStick.x) + 0.5f) / 127.5f;
			m_leftStickY = (float(inState.leftStick.y) + 0.5f) / 127.5f;
			m_rightStickX = (float(inState.rightStick.x) + 0.5f) / 127.5f;
			m_rightStickY = (float(inState.rightStick.y) + 0.5f) / 127.5f;

			// Send output to the controller
			DS5W::setDeviceOutputState(&m_dsContext, &outState);
		}
	}
}

bool DualSense::buttonDown(GamePadButton button)
{
	return m_buttonDown[button];
}

bool DualSense::buttonPressed(GamePadButton button)
{
	return m_buttonDown[button] && !m_buttonDownLastFrame[button];
}

bool DualSense::buttonUp(GamePadButton button)
{
	return !m_buttonDown[button];
}

bool DualSense::buttonReleased(GamePadButton button)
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

bool DualSense::connected()
{
	return m_connected;
}
