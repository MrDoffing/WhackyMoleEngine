#pragma once
#include "ds5w.h"

class DualSense 
{
public:
	enum DSButton {
		CROSS,
		CIRCLE,
		SQUARE,
		TRIANGLE,
		D_LEFT,
		D_RIGHT,
		D_UP,
		D_DOWN,
		L1,
		R1,
		L2,
		R2,
		L3,
		R3,
		START,
		SELECT,
		NR_OF_BUTTONS
	};
private:
	// Context for controller
	std::unique_ptr<DS5W::DeviceContext> m_dsContext = nullptr;

	bool m_buttonDown[DSButton::NR_OF_BUTTONS] = { false };
	bool m_buttonDownLastFrame[DSButton::NR_OF_BUTTONS] = { false };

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

	bool buttonDown(DSButton button);
	bool buttonPressed(DSButton button);
	bool buttonUp(DSButton button);
	bool buttonReleased(DSButton button);

	float lsX();
	float lsY();
	float rsX();
	float rsY();

	void setVibration(float left, float right);
	void digTrigger();
	void fuseTrigger();
};