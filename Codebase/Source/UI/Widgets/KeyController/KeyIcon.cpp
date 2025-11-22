#include "pch.h"
#include "UIFonts.h"
#include "KeyIcon.h"
#include "Palette.h"
#include "UITextFormats.h"

keyInfo keyIcon::findXboxIcon(keyInfo& key, std::wstring binding)
{
	//Do not change the float2 coords to change size, they reflect the dimensions of the image
	key.normalFilepath = L"Xbox_" + binding + L"_Normal.svg";
	key.pressedFilepath = L"Xbox_" + binding + L"_Pressed.svg";

	if (binding == L"NA") {
		key = setErrorIcon(key);
	}
	if (binding == L"A" || binding == L"B" || binding == L"X" || binding == L"Y" || binding == L"Start" || binding == L"View")
	{
		key.normalSize = float2(95.0f, 100.0f);
		key.pressedSize = float2(95.0f, 95.0f);
	}
	else if (binding == L"D-left" || binding == L"D-right" || binding == L"D-down")
	{
		key.normalSize = float2(115.0f, 120.0f);
		key.pressedSize = float2(115.0f, 120.0f);
	}
	else if (binding == L"D-up")
	{
		key.normalSize = float2(115.0f, 120.0f);
		key.pressedSize = float2(115.0f, 117.5f);
	}
	else if (binding == L"LB" || binding == L"RB")
	{
		key.normalSize = float2(150.0f, 90.0f);
		key.pressedSize = float2(150.0f, 83.0f);
	}
	else if (binding == L"LT" || binding == L"RT")
	{
		key.normalSize = float2(110.0f, 105.0f);
		key.pressedSize = float2(110.0f, 100.0f);
	}
	else if (binding == L"LS" || binding == L"RS")
	{
		key.normalSize = float2(100.0f, 100.0f);
		key.pressedSize = float2(100.0f, 100.0f);
	}
	else
	{
		key = setErrorIcon(key);
	}

	return key;
}

keyInfo keyIcon::findPlaystationIcon(keyInfo& key, std::wstring binding)
{
	//Do not change the float2 coords to change size, they reflect the dimensions of the image
	key.normalFilepath = L"Playstation_" + binding + L"_Normal.svg";
	key.pressedFilepath = L"Playstation_" + binding + L"_Pressed.svg";

	if (binding == L"NA") {
		key = setErrorIcon(key);
	}
	if (binding == L"X" || binding == L"Circle" || binding == L"Square" || binding == L"Triangle")
	{
		key.normalSize = float2(95.0f, 100.0f);
		key.pressedSize = float2(95.0f, 95.0f);
	}
	else if (binding == L"D-left" || binding == L"D-right" || binding == L"D-down")
	{
		key.normalSize = float2(115.0f, 120.0f);
		key.pressedSize = float2(115.0f, 120.0f);
	}
	else if (binding == L"D-up")
	{
		key.normalSize = float2(115.0f, 120.0f);
		key.pressedSize = float2(115.0f, 117.5f);
	}
	else if (binding == L"L1" || binding == L"R1")
	{
		key.normalSize = float2(100.0f, 100.0f);
		key.pressedSize = float2(100.0f, 95.0f);
	}
	else if (binding == L"L2" || binding == L"R2")
	{
		key.normalSize = float2(110.0f, 105.0f);
		key.pressedSize = float2(110.0f, 100.0f);
	}
	else if (binding == L"L3" || binding == L"R3")
	{
		key.normalSize = float2(100.0f, 100.0f);
		key.pressedSize = float2(100.0f, 100.0f);
	}
	else if (binding == L"Options" || binding == L"Share")
	{
		key.normalSize = float2(60.0f, 100.0f);
		key.pressedSize = float2(60.0f, 95.0f);
	}
	else
	{
		key = setErrorIcon(key);
	}

	return key;
}

keyInfo keyIcon::findSwitchIcon(keyInfo& key, std::wstring binding)
{
	//Do not change the float2 coords to change size, they reflect the dimensions of the image
	key.normalFilepath = L"Switch_" + binding + L"_Normal.svg";
	key.pressedFilepath = L"Switch_" + binding + L"_Pressed.svg";

	if (binding == L"NA") {
		key = setErrorIcon(key);
	}
	if (binding == L"A" || binding == L"B" || binding == L"X" || binding == L"Y")
	{
		key.normalSize = float2(95.0f, 100.0f);
		key.pressedSize = float2(95.0f, 95.0f);
	}
	else if (binding == L"D-left" || binding == L"D-right" || binding == L"D-down")
	{
		key.normalSize = float2(115.0f, 120.0f);
		key.pressedSize = float2(115.0f, 120.0f);
	}
	else if (binding == L"D-up")
	{
		key.normalSize = float2(115.0f, 120.0f);
		key.pressedSize = float2(115.0f, 117.5f);
	}
	else if (binding == L"L" || binding == L"R") //TODO
	{
		key = setErrorIcon(key);
	}
	else if (binding == L"ZL" || binding == L"ZR") //TODO
	{
		key = setErrorIcon(key);
	}
	else if (binding == L"LS" || binding == L"RS")
	{
		key.normalSize = float2(100.0f, 100.0f);
		key.pressedSize = float2(100.0f, 100.0f);
	}
	else
	{
		//TODO
		//plus, minus
		key = setErrorIcon(key);
	}

	return key;
}

void keyIcon::refreshUI()
{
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

float keyIcon::calcuateSize(keyIcon::ButtonSize size, float current)
{
	float newSize = current;

	if (size == keyIcon::ButtonSize::LARGE)
		newSize = current * 0.66f;
	else if (size == keyIcon::ButtonSize::MEDIUM)
		newSize = current * 0.5f;
	else if (size == keyIcon::ButtonSize::SMALL)
		newSize = current * 0.33f;

	return newSize;
}

//Gets called when we either cant find an icon, or icon does not exist
keyInfo keyIcon::setErrorIcon(keyInfo& key)
{
	key.normalFilepath = L"NA_NA.svg";
	key.pressedFilepath = key.normalFilepath;
	key.normalSize = float2(100.0f, 100.0f);
	key.pressedSize = float2(100.0f, 100.0f);

	return key;
}

keyInfo keyIcon::findMouseIcon(keyInfo& key, std::wstring binding)
{
	//Size is the same no matter the key for now
	if (binding == L"NA") {
		key = setErrorIcon(key);
	}
	else if (binding == L"Side-1" || binding == L"Side-2") {
		key.normalFilepath = L"Mouse_" + binding + L"_Normal.svg";
		key.pressedFilepath = L"Mouse_" + binding + L"_Pressed.svg";
		key.normalSize = float2(75.0f, 110.0f);
		key.pressedSize = key.normalSize;
	}
	else
	{
		key.normalFilepath = L"Mouse_" + binding + L"_Normal.svg";
		key.pressedFilepath = L"Mouse_" + binding + L"_Pressed.svg";
		key.normalSize = float2(70.0f, 110.0f);
		key.pressedSize = key.normalSize;
	}

	return key;
}

keyInfo keyIcon::findKeyboardIcon(keyInfo& key, std::wstring binding)
{
	//Do not change the float2 coords to change size, they reflect the dimensions of the image
	key.normalFilepath = L"Keyboard_" + binding + L"_Normal.svg";
	key.pressedFilepath = L"Keyboard_" + binding + L"_Pressed.svg";

	if (binding == L"NA") {
		key = setErrorIcon(key);
	}
	else if (binding == L"Space")
	{
		key.normalSize = float2(250.0f, 90.0f);
		key.pressedSize = float2(250.0f, 85.0f);
	}
	else if (binding == L"Enter")
	{
		key.normalSize = float2(100.0f, 110.0f);
		key.pressedSize = float2(100.0f, 105.0f);
	}
	else if (binding == L"Back")
	{
		key.normalSize = float2(175.0f, 90.0f);
		key.pressedSize = float2(175.0f, 85.0f);
	}
	else if (binding == L"Left Shift" || binding == L"Right Shift")
	{
		key.normalFilepath = L"Keyboard_Shift_Normal.svg";
		key.pressedFilepath = L"Keyboard_Shift_Pressed.svg";
		key.normalSize = float2(175.0f, 90.0f);
		key.pressedSize = float2(175.0f, 85.0f);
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
		key.normalSize = float2(175.0f, 90.0f);
		key.pressedSize = float2(175.0f, 85.0f);
	}
	//Short key
	else
	{
		m_keyTextNormal->setText(binding);
		m_keyTextPressed->setText(binding);
		key.normalFilepath = L"Keyboard_Key_Normal.svg";
		key.pressedFilepath = L"Keyboard_Key_Pressed.svg";
		key.normalSize = float2(80.0f, 90.0f);
		key.pressedSize = float2(80.0f, 85.0f);
	}
	return key;
}

//because of the unique ratio between all icons, size has to be calcuated, icons will always be HorAlign::Center, VerAlign::Bottom because of animation
keyIcon::keyIcon(float2 position, keyIcon::ButtonSize size, Controls::ControlFunction function, ConsoleType type) noexcept
{
	m_UIRoot = std::make_shared<UIGroup>();
	UINode::addChild(m_UIRoot);

	m_console = type;
	m_position = position;
	m_size = size;
	m_function = function;
	m_keyFontSize = 72.0f;

	//check controller type and keybinding to read the correct file
	if (m_console == ConsoleType::DYNAMIC)
		m_controllerType = Controls::getControllerType(m_function);
	else if (m_console == ConsoleType::KEYBOARD)
		m_controllerType = L"Keyboard";
	else if (m_console == ConsoleType::MOUSE)
		m_controllerType = L"Mouse";
	else if (m_console == ConsoleType::XBOX)
		m_controllerType = L"Xbox";
	else if (m_console == ConsoleType::PLAYSTATION)
		m_controllerType = L"Playstation";
	else if (m_console == ConsoleType::SWITCH)
		m_controllerType = L"Switch";
	else
		m_controllerType = L"NA";

	m_keyboardFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), calcuateSize(m_size, m_keyFontSize));

	m_keyTextNormal = std::make_shared<Text>(
		UIPosition(position, float2(100.0f, 100.0f), HorAlign::Center, VerAlign::Bottom),
		m_keyboardFormat,
		L""
	);

	m_keyTextPressed = std::make_shared<Text>(
		UIPosition(position, float2(100.0f, 100.0f), HorAlign::Center, VerAlign::Bottom),
		m_keyboardFormat,
		L""
	);

	m_keyTextNormal->setColor(UIPalette::V2::White);
	m_keyTextPressed->setColor(Color(0x7F708A, 1.0f));
	m_keyTextNormal->setVisibility(false);
	m_keyTextPressed->setVisibility(false);

	m_keyNormal = std::make_shared<SVGLoader>(UIPosition(position, float2(100.0f, 100.0f), HorAlign::Center, VerAlign::Bottom), L"NA_NA.svg");
	m_keyPressed = std::make_shared<SVGLoader>(UIPosition(position, float2(100.0f, 100.0f), HorAlign::Center, VerAlign::Bottom), L"NA_NA.svg");
	m_keyPressed->setVisibility(false);

	//I do not understand at all why I have to call this function twice in the beginning to update the size of the icons, everything else works just fine
	setKey();

	m_UIRoot->addChild(m_keyNormal);
	m_UIRoot->addChild(m_keyPressed);
	m_keyNormal->addChild(m_keyTextNormal);
	m_keyPressed->addChild(m_keyTextPressed);

}

void keyIcon::setOpacity(float alpha)
{
	m_keyNormal->setOpacity(alpha);
	m_keyPressed->setOpacity(alpha);
	m_keyTextNormal->setOpacity(alpha);
	m_keyTextPressed->setOpacity(alpha);
}

float2 keyIcon::getIconSize() const
{
	return m_keyNormal->getUIPosition().getSize();
}

void keyIcon::setControlFunction(Controls::ControlFunction function)
{
	m_function = function;
	setKey();
}

void keyIcon::setKey()
{
	keyInfo key;

	//because different keys have different shapes, we need to adjust based on the key icon
	if (m_controllerType == L"Keyboard") {
		key = findKeyboardIcon(key, Controls::getKeyboardString(m_function));
		m_keyTextNormal->setText(Controls::getKeyboardString(m_function));
		m_keyTextPressed->setText(Controls::getKeyboardString(m_function));

		if (m_binding == L"Enter" || m_binding == L"Back" || m_binding == L"Left Shift" || m_binding == L"Right Shift")
		{
			m_keyTextNormal->setText(L"");
			m_keyTextPressed->setText(L"");
		}
	}
	else if (m_controllerType == L"Mouse")
		key = findMouseIcon(key, Controls::getMouseString(m_function));
	else if (m_controllerType == L"Xbox")
		key = findXboxIcon(key, Controls::getXboxString(m_function));
	else if (m_controllerType == L"Playstation")
		key = findPlaystationIcon(key, Controls::getPlaystationString(m_function));
	else if (m_controllerType == L"Switch")
		key = findSwitchIcon(key, Controls::getSwitchString(m_function));
	else
		key = setErrorIcon(key);


	key.normalSize.x = calcuateSize(m_size, key.normalSize.x);
	key.normalSize.y = calcuateSize(m_size, key.normalSize.y);

	key.pressedSize.x = calcuateSize(m_size, key.pressedSize.x);
	key.pressedSize.y = calcuateSize(m_size, key.pressedSize.y);

	//because of the "pushdown" visual the icons have to be alligned at the bottom.
	m_keyNormal->setUIPosition(UIPosition(m_position, key.normalSize, HorAlign::Center, VerAlign::Bottom));
	m_keyPressed->setUIPosition(UIPosition(m_position, key.pressedSize, HorAlign::Center, VerAlign::Bottom));
	m_keyTextNormal->setUIPosition(UIPosition(m_position, key.normalSize, HorAlign::Center, VerAlign::Bottom));
	m_keyTextPressed->setUIPosition(UIPosition(m_position, key.pressedSize, HorAlign::Center, VerAlign::Bottom));

	m_keyNormal->load(key.normalFilepath);
	m_keyPressed->load(key.pressedFilepath);
}

void keyIcon::updateKey()
{
	if (m_console == ConsoleType::DYNAMIC && m_controllerType != Controls::getControllerType(m_function)) {
		m_controllerType = Controls::getControllerType(m_function);
		setKey();
	}

	if (m_binding != Controls::getBinding(m_function)) {
		m_binding = Controls::getBinding(m_function);
		setKey();
	}
	
	//Only play the press animation if the controller matches the input
	if (m_console == ConsoleType::DYNAMIC || m_controllerType == Controls::getControllerType(m_function)) {
		if (Controls::controlDown(m_function)) {
			m_keyNormal->setVisibility(false);
			m_keyPressed->setVisibility(true);

			//We only need to show text for keyboard
			if (m_controllerType == L"Keyboard")
			{
				m_keyTextNormal->setVisibility(false);
				m_keyTextPressed->setVisibility(true);
			}
			else
			{
				m_keyTextNormal->setVisibility(false);
				m_keyTextPressed->setVisibility(false);
			}
		}
		else
		{
			m_keyNormal->setVisibility(true);
			m_keyPressed->setVisibility(false);

			//We only need to show text for keyboard
			if (m_controllerType == L"Keyboard")
			{
				m_keyTextNormal->setVisibility(true);
				m_keyTextPressed->setVisibility(false);
			}
			else
			{
				m_keyTextNormal->setVisibility(false);
				m_keyTextPressed->setVisibility(false);
			}
		}
	}
}
