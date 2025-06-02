#include "pch.h"
#include "UIFonts.h"
#include "KeyIcon.h"
#include "UIPalette.h"
#include "UITextFormats.h"

keyInfo keyIcon::findXboxIcon(keyInfo& key, std::wstring binding)
{
	//Do not change the float2 coords to change size, they reflect the dimensions of the image
	key.normalFilepath = L"Xbox_" + binding + L"_Normal.svg";
	key.pressedFilepath = L"Xbox_" + binding + L"_Pressed.svg";

	if (binding == L"A" || binding == L"B" || binding == L"X" || binding == L"Y")
	{
		key.normalSize = float2(100.0f, 110.0f);
		key.pressedSize = float2(100.0f, 100.0f);
	}
	else if (binding == L"D-left" || binding == L"D-right")
	{
		key.normalSize = float2(115.0f, 110.0f);
		key.pressedSize = float2(111.5f, 110.0f);
	}
	else if (binding == L"D-up")
	{
		key.normalSize = float2(110.0f, 115.0f);
		key.pressedSize = float2(110.0f, 111.5f);
	}
	else if (binding == L"D-down")
	{
		key.normalSize = float2(110.0f, 110.0f);
		key.pressedSize = key.normalSize;
	}
	else if (binding == L"LB" || binding == L"RB")
	{
		key.normalSize = float2(153.8f, 97.7f);
		key.pressedSize = float2(151.3f, 90.1f);
	}
	else if (binding == L"LT" || binding == L"RT")
	{
		key.normalSize = float2(153.8f, 97.7f);
		key.pressedSize = float2(151.3f, 90.1f);
	}
	else if (binding == L"LS" || binding == L"RS")
	{
		key.normalSize = float2(153.8f, 97.7f);
		key.pressedSize = float2(153.8f, 97.7f);
	}
	else 
	{
		key.normalFilepath = L"NA_NA.svg";
		key.pressedFilepath = key.normalFilepath;
		key.normalSize = float2(100.0f, 100.0f);
		key.pressedSize = key.normalSize;
	}

	return key;
}

keyInfo keyIcon::findPlaystationIcon(keyInfo& key, std::wstring binding)
{
	//TODO:
	key.normalFilepath = L"NA_NA.svg";
	key.pressedFilepath = key.normalFilepath;
	key.normalSize = float2(100.0f, 100.0f);
	key.pressedSize = key.normalSize;

	return key;
}

keyInfo keyIcon::findSwitchIcon(keyInfo& key, std::wstring binding)
{
	//TODO:
	key.normalFilepath = L"NA_NA.svg";
	key.pressedFilepath = key.normalFilepath;
	key.normalSize = float2(100.0f, 100.0f);
	key.pressedSize = key.normalSize;

	return key;
}

void keyIcon::draw(const D2D1::Matrix3x2F& transform)
{

	if (m_keyNormal->isVisible())
	{
		m_keyNormal->render(transform);
		m_keyTextNormal->render(transform);
	}
	else 
	{
		m_keyPressed->render(transform);
		m_keyTextPressed->render(transform);
	}
}

keyInfo keyIcon::findMouseIcon(keyInfo& key, std::wstring binding)
{
	//Size is the same no matter the key for now
	key.normalFilepath = L"Mouse_" + binding + L"_Normal.svg";
	key.pressedFilepath = L"Mouse_" + binding + L"_Pressed.svg";
	key.normalSize = float2(70.0f, 110.0f);
	key.pressedSize = key.normalSize;

	return key;
}

keyInfo keyIcon::findKeyboardIcon(keyInfo& key, std::wstring binding)
{
	//Do not change the float2 coords to change size, they reflect the dimensions of the image
	key.normalFilepath = L"Keyboard_" + binding + L"_Normal.svg";
	key.pressedFilepath = L"Keyboard_" + binding + L"_Pressed.svg";

	if (binding == L"Space")
	{
		key.normalSize = float2(153.8f, 97.7f);
		key.pressedSize = float2(151.3f, 90.1f);
	}
	//Enter
	else if (binding == L"Enter")
	{
		key.normalSize = float2(153.8f, 97.7f);
		key.pressedSize = float2(151.3f, 90.1f);
	}
	else if (binding == L"Back")
	{
		key.normalSize = float2(153.8f, 97.7f);
		key.pressedSize = float2(151.3f, 90.1f);
	}
	else if (binding == L"Left Shift" || binding == L"Right Shift")
	{
		key.normalFilepath = L"Keyboard_Shift_Normal.svg";
		key.pressedFilepath = L"Keyboard_Shift_Pressed.svg";
		key.normalSize = float2(153.8f, 97.7f);
		key.pressedSize = float2(151.3f, 90.1f);
	}
	//Long key
	else if (binding == L"Tab" ||
		binding == L"CapsLock" ||
		binding == L"Left Control" ||
		binding == L"Right Control" ||
		binding == L"Left Alt" ||
		binding == L"Right Alt")
	{
		m_keyTextNormal->setText(binding);
		m_keyTextPressed->setText(binding);
		key.normalFilepath = L"Keyboard_KeyLong_Normal.svg";
		key.pressedFilepath = L"Keyboard_KeyLong_Pressed.svg";
		key.normalSize = float2(153.8f, 97.7f);
		key.pressedSize = float2(151.3f, 90.1f);
	}
	//Short key
	else
	{
		m_keyTextNormal->setText(binding);
		m_keyTextPressed->setText(binding);
		key.normalFilepath = L"Keyboard_Key_Normal.svg";
		key.pressedFilepath = L"Keyboard_Key_Pressed.svg";
		key.normalSize = float2(153.8f, 97.7f);
		key.pressedSize = float2(151.3f, 90.1f);
	}
	return key;
}

keyIcon::keyIcon(GridPosition position, Controls::ControlFunction function) noexcept
{
	m_UIRoot = std::make_shared<UIGroup>();
	//UINode::addChild(m_UIRoot);

	m_keyTextNormal = std::make_shared<Text>(
		position,
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			m_keyFontSize,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L""
	);

	m_keyTextPressed = std::make_shared<Text>(
		position,
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			m_keyFontSize,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L""
	);

	m_keyTextNormal->setColor(UIPalette::V2::DarkRed);
	m_keyTextPressed->setColor(Color(0x7F708A, 1.0f));
	m_keyTextNormal->setVisibility(false);
	m_keyTextPressed->setVisibility(false);

	m_keyNormal = std::make_shared<SVGLoader>(position, L"NA_NA.svg");
	m_keyPressed = std::make_shared<SVGLoader>(position, L"NA_NA.svg");

	this->setKey(function);

	m_UIRoot->addChild(m_keyNormal);
	m_UIRoot->addChild(m_keyPressed);
	m_keyNormal->addChild(m_keyTextNormal);
	m_keyPressed->addChild(m_keyTextPressed);

}

void keyIcon::setKey(Controls::ControlFunction function)
{
	//check controller type and keybinding to read the correct file
	if (m_controllerType != Controls::getControllerType(function)) 
	{
		m_controllerType = Controls::getControllerType(function);
		std::wstring binding = Controls::getBinding(function);
		m_function = function;
		keyInfo key;

		//because different keys have different shapes, we need to adjust based on the key icon
		if (m_controllerType == L"Keyboard")
			key = findKeyboardIcon(key, Controls::getBinding(function));
		else if (m_controllerType == L"Mouse")
			key = findMouseIcon(key, Controls::getBinding(function));
		else if (m_controllerType == L"Xbox")
			key = findXboxIcon(key, Controls::getBinding(function));
		else if (m_controllerType == L"Playstation")
			key = findPlaystationIcon(key, Controls::getBinding(function));
		else if (m_controllerType == L"Switch")
			key = findSwitchIcon(key, Controls::getBinding(function));
		else
		{
			key.normalFilepath = L"NA_NA.svg";
			key.pressedFilepath = key.normalFilepath;
			key.normalSize = float2(100.0f, 100.0f);
			key.pressedSize = key.normalSize;
		}

		//because of the "pushdown" visual the icons have to be alligned at the bottom.
		m_keyNormal->load(key.normalFilepath);
		m_keyPressed->load(key.pressedFilepath);

		float2 position = float2(m_keyNormal->getAbsolutePositon().m_center.x, m_keyNormal->getAbsolutePositon().m_bottom);

		m_keyNormal->setGridPosition(GridPosition(position, key.normalSize, HorAlign::Center, VerAlign::Bottom));
		m_keyPressed->setGridPosition(GridPosition(position, key.pressedSize, HorAlign::Center, VerAlign::Bottom));
		m_keyTextNormal->setGridPosition(GridPosition(position, key.normalSize, HorAlign::Center, VerAlign::Bottom));
		m_keyTextNormal->setGridPosition(GridPosition(position, key.pressedSize, HorAlign::Center, VerAlign::Bottom));
	}

}

void keyIcon::updateKey()
{
	this->setKey(m_function);

	//pos.y = SmoothInterpolate(pos.y, desiredYPos, 8.f, dt);
	if (Controls::controlDown(m_function)) {
		m_keyNormal->setVisibility(false);
		m_keyPressed->setVisibility(true);
		if (m_controllerType == L"Keyboard")
		{
			m_keyTextNormal->setVisibility(false);
			m_keyTextPressed->setVisibility(true);
		}
	}
	else
	{
		m_keyNormal->setVisibility(true);
		m_keyPressed->setVisibility(false);
		if (m_controllerType == L"Keyboard")
		{
			m_keyTextNormal->setVisibility(false);
			m_keyTextPressed->setVisibility(true);
		}
	}
}
