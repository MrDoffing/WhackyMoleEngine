#pragma once
#include "Controls.h"
#include "UIComponent.h"
#include "UIGroup.h"
#include "Text.h"
#include "SVGLoader.h"

struct keyInfo
{
	float2 normalSize = float2();
	float2 pressedSize = float2();
	std::wstring normalFilepath = L"";
	std::wstring pressedFilepath = L"";
};

class keyIcon : public UIComponent {
public:
	//For size testing only atm
	enum ButtonSize {
		LARGE = 3, //90, 90 for square shapes, 100, 100 for circle
		MEDIUM = 2, //65, 65
		SMALL = 1, //40, 40
		DEFAULT = 0	//file svg size, good for keybinds
	};
private:
	//smoother layout and movement of UI
	std::shared_ptr<UIGroup> m_UIRoot;

	//KEYBOARD ONLY
	const float m_keyFontSize = 14.0f;
	std::shared_ptr<Text> m_keyTextNormal;
	std::shared_ptr<Text> m_keyTextPressed;

	//MOUSE
	const float2 m_MouseNormal = float2(153.8f, 97.7f);
	const float2 m_MousePressed = float2(151.3f, 90.1f);

	//Base
	std::shared_ptr<SVGLoader> m_keyNormal;
	std::shared_ptr<SVGLoader> m_keyPressed;

	//Controls::ControllerType m_controller;
	std::wstring m_controllerType;
	Controls::ControlFunction m_function;
	keyIcon::ButtonSize m_size;
	float2 m_position;


	keyInfo findMouseIcon(keyInfo &key, std::wstring binding);
	keyInfo findKeyboardIcon(keyInfo& key, std::wstring binding);
	keyInfo findXboxIcon(keyInfo& key, std::wstring binding);
	keyInfo findPlaystationIcon(keyInfo& key, std::wstring binding);		//We do not have any icons for this yet
	keyInfo findSwitchIcon(keyInfo& key, std::wstring binding);			//We do not have any icons for this yet

	void setKey();
	void draw(const D2D1::Matrix3x2F& transform) override;
	float2 calcuateSize(keyIcon::ButtonSize size, float2 currentSize, float diffNormalPressed);
public:
	keyIcon(float2 position, keyIcon::ButtonSize size, Controls::ControlFunction function) noexcept;
	virtual ~keyIcon() = default;
	void updateKey();
};

