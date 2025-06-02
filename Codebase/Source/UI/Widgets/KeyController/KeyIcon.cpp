#include "pch.h"
#include "UIFonts.h"
#include "KeyIcon.h"
#include "UIPalette.h"
#include "UITextFormats.h"

keyInfo keyIcon::findXboxIcon(std::wstring binding)
{
	//Do not change the float2 coords to change size, they reflect the dimensions of the image
	keyInfo key;
	key.normalFilepath = L"Xbox_" + binding + L"_Normal";
	key.pressedFilepath = L"Xbox_" + binding + L"_Pressed";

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

	return key;
}

keyInfo keyIcon::findPlaystationIcon(std::wstring binding)
{
	//TODO:
	keyInfo key;
	return key;
}

keyInfo keyIcon::findSwitchIcon(std::wstring binding)
{
	//TODO:
	keyInfo key;
	return key;
}

keyInfo keyIcon::findMouseIcon(std::wstring binding)
{
	//Size is the same no matter the key for now
	keyInfo key;

	key.normalFilepath = L"Xbox_" + binding + L"_Normal";
	key.pressedFilepath = L"Xbox_" + binding + L"_Pressed";
	key.normalSize = float2(70.0f, 110.0f);
	key.pressedSize = key.normalSize;

	return key;
}

keyInfo keyIcon::findKeyboardIcon(std::wstring binding)
{
	//Do not change the float2 coords to change size, they reflect the dimensions of the image
	keyInfo key;
	key.normalFilepath = L"Keyboard_" + binding + L"_Normal";
	key.pressedFilepath = L"Keyboard_" + binding + L"_Pressed";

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
		key.normalFilepath = L"Keyboard_Shift_Normal";
		key.pressedFilepath = L"Keyboard_Shift_Pressed";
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
		key.normalFilepath = L"Keyboard_KeyLong_Normal";
		key.pressedFilepath = L"Keyboard_KeyLong_Pressed";
		key.normalSize = float2(153.8f, 97.7f);
		key.pressedSize = float2(151.3f, 90.1f);
	}
	//Short key
	else
	{
		m_keyTextNormal->setText(binding);
		m_keyTextPressed->setText(binding);
		key.normalFilepath = L"Keyboard_Key_Normal";
		key.pressedFilepath = L"Keyboard_Key_Pressed";
		key.normalSize = float2(153.8f, 97.7f);
		key.pressedSize = float2(151.3f, 90.1f);
	}
	return key;
}

keyIcon::keyIcon(GridPosition position) noexcept
{
	m_UIRoot = std::make_shared<UIGroup>();
	UINode::addChild(m_UIRoot);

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

	m_keyTextNormal->setColor(UIPalette::V2::White);
	m_keyTextPressed->setColor(Color(0x7F708A, 1.0f));
}

void keyIcon::setKey(float2 position, Controls::ControlFunction function)
{
	//check controller type and keybinding to read the correct file
	std::wstring controllerType = Controls::getControllerType(function);
	std::wstring binding = Controls::getBinding(function);

	keyInfo key;

	//because different keys have different shapes, we need to adjust based on the key icon
	if (controllerType == L"Keyboard")
		key = findKeyboardIcon(Controls::getBinding(function));
	else if (controllerType == L"Mouse")
		key = findMouseIcon(Controls::getBinding(function));
	else if (controllerType == L"Xbox")
		key = findXboxIcon(Controls::getBinding(function));
	else if (controllerType == L"Playstation")
		key = findPlaystationIcon(Controls::getBinding(function));
	else if (controllerType == L"Switch")
		key = findSwitchIcon(Controls::getBinding(function));

	//because of the "pushdown" visual the icons have to be alligned at the bottom.
	m_keyNormal = std::make_shared<SVGLoader>(GridPosition(position, key.normalSize, HorAlign::Center, VerAlign::Bottom), key.normalFilepath);
	m_keyPressed = std::make_shared<SVGLoader>(GridPosition(position, key.pressedSize, HorAlign::Center, VerAlign::Bottom), key.pressedFilepath);

	m_UIRoot->addChild(m_keyNormal);
	m_UIRoot->addChild(m_keyPressed);
	m_keyNormal->addChild(m_keyTextNormal);
	m_keyPressed->addChild(m_keyTextPressed);
}

void keyIcon::updateKey(Controls::ControlFunction function)
{
	//pos.y = SmoothInterpolate(pos.y, desiredYPos, 8.f, dt);
	if (Controls::controlPressed(function)) {
		m_keyNormal->setVisibility(false);
		m_keyPressed->setVisibility(true);
	}
	else
	{
		m_keyNormal->setVisibility(true);
		m_keyPressed->setVisibility(false);
	}
}
