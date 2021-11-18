#pragma once
#include "JoyShockLibrary.h"
#include "GamePadButton.h"

class JoyShock
{
private:
	std::shared_ptr<int> m_connectedDevices = nullptr;
	int m_nrOfConnectedDevices = 0;

	ControllerType m_controllerType = ControllerType::NONE;
	int m_leftJoyCon = -1;
	int m_rightJoyCon = -1;
	int m_controllerId = -1;

	bool m_buttonDown[GamePadButton::NR_OF_BUTTONS] = { false };
	bool m_buttonDownLastFrame[GamePadButton::NR_OF_BUTTONS] = { false };

	float m_deadZone = 0.1f;
public:
	JoyShock();
	~JoyShock();

	void update();

	bool buttonDown(GamePadButton button);
	bool buttonPressed(GamePadButton button);
	bool buttonUp(GamePadButton button);
	bool buttonReleased(GamePadButton button);

	float lsX();
	float lsY();
	float rsX();
	float rsY();

	void setVibration(float left, float right);

	ControllerType getControllerType();
};