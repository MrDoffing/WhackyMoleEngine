#pragma once
#include "JoyShockLibrary.h"
#include "GamePadButton.h"

class JoyShock
{
private:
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
};