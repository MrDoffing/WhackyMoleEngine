#include "pch.h"
#include "JoyShock.h"

JoyShock::JoyShock()
{
}

JoyShock::~JoyShock()
{
}

void JoyShock::update()
{
}

bool JoyShock::buttonDown(GamePadButton button)
{
	return false;
}

bool JoyShock::buttonPressed(GamePadButton button)
{
	return false;
}

bool JoyShock::buttonUp(GamePadButton button)
{
	return false;
}

bool JoyShock::buttonReleased(GamePadButton button)
{
	return false;
}

float JoyShock::lsX()
{
	return 0.0f;
}

float JoyShock::lsY()
{
	return 0.0f;
}

float JoyShock::rsX()
{
	return 0.0f;
}

float JoyShock::rsY()
{
	return 0.0f;
}

void JoyShock::setVibration(float left, float right)
{
}
