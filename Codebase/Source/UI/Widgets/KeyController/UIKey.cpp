#include "pch.h"
#include "_UIWidgets.h"
#include "Controls.h"
#include "UIKey.h"

UIKey::UIKey() noexcept
{
}

void UIKey::setKey(Controls::ControlFunction function)
{
	//check controller type and keybinding to read the correct file
	std::wstring controllerType = Controls::getControllerType(function);
	std::wstring binding = Controls::getBinding(function);

	std::wstring keyNormal = L"";
	std::wstring keyPressed = L"";

	//because different keys have different shapes, we need to adjust based on the key
	if (controllerType == L"Keyboard")
	{
		//Space
		if(binding == L"Space")
		{ 
			keyNormal = controllerType + L"_Space_Normal";
			keyPressed = controllerType + L"_Space_Pressed";
		}
		//Enter
		else if (binding == L"Enter")
		{
			keyNormal = controllerType + L"_Enter_Normal";
			keyPressed = controllerType + L"_Enter_Pressed";
		}
		else if (binding == L"Back")
		{
			keyNormal = controllerType + L"_Back_Normal";
			keyPressed = controllerType + L"_Back_Pressed";
		}
		else if (binding == L"Left Shift" || binding == L"Right Shift")
		{
			keyNormal = controllerType + L"_Shift_Normal";
			keyPressed = controllerType + L"_Shift_Pressed";
		}
		//Long key
		else if ( binding == L"Tab" || 
			binding == L"CapsLock" || 
			binding == L"Left Control" ||
			binding == L"Right Control" ||
			binding == L"Left Alt" ||
			binding == L"Right Alt")
		{
			m_keyText->setText(binding);
			keyNormal = controllerType + L"_KeyLong_Normal";
			keyPressed = controllerType + L"_KeyLong_Pressed";
		}
		//Short key
		else
		{
			m_keyText->setText(binding);
			keyNormal = controllerType + L"_Key_Normal";
			keyPressed = controllerType + L"_Key_Pressed";
		}
	}
	//Xbox, Playstation, Switch or Mouse
	else
	{
		keyNormal = controllerType + L"_" + binding + L"_Normal";
		keyPressed = controllerType + L"_" + binding + L"_Pressed";
	}
}

void UIKey::updateKey(double dt)
{
	//pos.y = SmoothInterpolate(pos.y, desiredYPos, 8.f, dt);
}
