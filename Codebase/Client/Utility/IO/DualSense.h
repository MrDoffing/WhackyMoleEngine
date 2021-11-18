#pragma once
#include "ds5w.h"
#include "GamePadButton.h"

class DualSense 
{
public:
	
private:
	// Context for controller
	DS5W::DeviceContext m_dsContext;
	bool m_connected = false;

	bool m_buttonDown[GamePadButton::NR_OF_BUTTONS] = { false };
	bool m_buttonDownLastFrame[GamePadButton::NR_OF_BUTTONS] = { false };

	float m_leftStickX = 0.0f;
	float m_leftStickY = 0.0f;
	float m_rightStickX = 0.0f;
	float m_rightStickY = 0.0f;

	float m_deadZone = 0.1f;

	float m_leftVibration = 0.0f;
	float m_rightVibration = 0.0f;

	bool m_digTrigger = false;
	double m_digTriggerTimer = 0.0f;
	
	bool m_fuseTrigger = false;
	double m_fuseTriggerTimer = 0.0f;

public:
	DualSense();
	~DualSense();

	void update(double dt);

	bool buttonDown(GamePadButton button);
	bool buttonPressed(GamePadButton button);
	bool buttonUp(GamePadButton button);
	bool buttonReleased(GamePadButton button);

	float lsX();
	float lsY();
	float rsX();
	float rsY();

	void setVibration(float left, float right);
	void digTrigger();
	void fuseTrigger();

	bool connected();
};