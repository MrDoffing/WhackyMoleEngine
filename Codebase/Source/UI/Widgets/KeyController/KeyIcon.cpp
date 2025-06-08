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
		key.normalSize = float2(115.0f, 115.0f);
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
		key.normalSize = float2(115.0f, 115.0f);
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
		key.normalSize = float2(115.0f, 115.0f);
		key.pressedSize = float2(115.0f, 117.5f);
	}
	else if (binding == L"L" || binding == L"R") //TODO
	{
		key.normalSize = float2(153.8f, 97.7f);
		key.pressedSize = float2(151.3f, 90.1f);
	}
	else if (binding == L"ZL" || binding == L"ZR") //TODO
	{
		key.normalSize = float2(153.8f, 97.7f);
		key.pressedSize = float2(151.3f, 90.1f);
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
	key.normalSize = float2(50.0f, 50.0f);
	key.pressedSize = key.normalSize;

	return key;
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

	m_controllerType = L"";
	m_console = type;
	m_position = position;
	m_size = size;
	m_function = function;

	m_keyTextNormal = std::make_shared<Text>(
		GridPosition(position, float2(100.0f, 100.0f), HorAlign::Center, VerAlign::Bottom),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			m_keyFontSize,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L""
	);

	m_keyTextPressed = std::make_shared<Text>(
		GridPosition(position, float2(100.0f, 100.0f), HorAlign::Center, VerAlign::Bottom),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			m_keyFontSize,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L""
	);

	m_keyTextNormal->setColor(UIPalette::V2::White);
	m_keyTextPressed->setColor(Color(0x7F708A, 1.0f));
	m_keyTextNormal->setVisibility(false);
	m_keyTextPressed->setVisibility(false);

	m_keyNormal = std::make_shared<SVGLoader>(GridPosition(position, float2(100.0f, 100.0f), HorAlign::Center, VerAlign::Bottom), L"NA_NA.svg");
	m_keyPressed = std::make_shared<SVGLoader>(GridPosition(position, float2(100.0f, 100.0f), HorAlign::Center, VerAlign::Bottom), L"NA_NA.svg");

	setKey();

	m_UIRoot->addChild(m_keyNormal);
	m_UIRoot->addChild(m_keyPressed);
	m_keyNormal->addChild(m_keyTextNormal);
	m_keyPressed->addChild(m_keyTextPressed);

}

void keyIcon::setKey()
{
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


	std::wstring binding = Controls::getBinding(m_function);
	keyInfo key;

	//because different keys have different shapes, we need to adjust based on the key icon
	if (m_controllerType == L"NA" || binding == L"NA") {
		key.normalFilepath = L"NA_NA.svg";
		key.pressedFilepath = key.normalFilepath;
		key.normalSize = float2(50.0f, 50.0f);
		key.pressedSize = key.normalSize;
	}
	else if (m_controllerType == L"Keyboard")
		key = findKeyboardIcon(key, Controls::getBinding(m_function));
	else if (m_controllerType == L"Mouse")
		key = findMouseIcon(key, Controls::getBinding(m_function));
	else if (m_controllerType == L"Xbox")
		key = findXboxIcon(key, Controls::getBinding(m_function));
	else if (m_controllerType == L"Playstation")
		key = findPlaystationIcon(key, Controls::getBinding(m_function));
	else if (m_controllerType == L"Switch")
		key = findSwitchIcon(key, Controls::getBinding(m_function));
	else
	{
		key.normalFilepath = L"NA_NA.svg";
		key.pressedFilepath = key.normalFilepath;
		key.normalSize = float2(50.0f, 50.0f);
		key.pressedSize = key.normalSize;
	}

	std::wstring test = m_keyNormal->getFile();

		//float diff = key.normalSize.y - key.pressedSize.y;
	key.normalSize.x = calcuateSize(m_size, key.normalSize.x);
	key.normalSize.y = calcuateSize(m_size, key.normalSize.y);
		//float diff = key.normalSize.y - key.pressedSize.y;
	key.pressedSize.x = calcuateSize(m_size, key.pressedSize.x);
	key.pressedSize.y = calcuateSize(m_size, key.pressedSize.y);


	//all of this only needs to be called when we change controller, but it stops refreshing when I try an if statement :( 
		//if (m_keyNormal->getFile() != key.normalFilepath) {
	m_keyNormal->load(key.normalFilepath);
	m_keyPressed->load(key.pressedFilepath);

	test = m_keyNormal->getFile();

	//because of the "pushdown" visual the icons have to be alligned at the bottom.
	m_keyNormal->setGridPosition(GridPosition(m_position, key.normalSize, HorAlign::Center, VerAlign::Bottom));
	m_keyPressed->setGridPosition(GridPosition(m_position, key.pressedSize, HorAlign::Center, VerAlign::Bottom));
	m_keyTextNormal->setGridPosition(GridPosition(m_position, key.normalSize, HorAlign::Center, VerAlign::Bottom));
	m_keyTextPressed->setGridPosition(GridPosition(m_position, key.pressedSize, HorAlign::Center, VerAlign::Bottom));
	m_keyTextNormal->setFontSize(calcuateSize(m_size, m_keyFontSize));
	m_keyTextPressed->setFontSize(calcuateSize(m_size, m_keyFontSize));
	//TEST
	m_keyTextNormal->setFontSize(8.0f);
	m_keyTextPressed->setFontSize(16.0f);
		//}
	//ErrorLogger::logError("(SVGLoader::loadSVG) Failed creating an svg document!", hr);
}

void keyIcon::updateKey()
{
	//m_controllerType = Controls::getControllerType(m_function);
	setKey();

	//pos.y = SmoothInterpolate(pos.y, desiredYPos, 8.f, dt);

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
