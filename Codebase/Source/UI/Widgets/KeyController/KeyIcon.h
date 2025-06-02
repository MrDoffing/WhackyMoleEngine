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
private:
	//smoother layout and movement of UI
	std::shared_ptr<UIGroup> m_UIRoot;

	//For size testing only atm
	enum { 
		LARGE = 2, //90, 90
		MEDIUM = 1, //65, 65
		SMALL = 0 //40, 40
	};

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
	Controls::ControlFunction m_function;


	keyInfo findMouseIcon(keyInfo &key, std::wstring binding);
	keyInfo findKeyboardIcon(keyInfo& key, std::wstring binding);
	keyInfo findXboxIcon(keyInfo& key, std::wstring binding);
	keyInfo findPlaystationIcon(keyInfo& key, std::wstring binding);		//We do not have any icons for this yet
	keyInfo findSwitchIcon(keyInfo& key, std::wstring binding);			//We do not have any icons for this yet

	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	keyIcon(GridPosition position = GridPosition()) noexcept;
	virtual ~keyIcon() = default;

	void setKey(float2 position, Controls::ControlFunction function);
	void updateKey();
};

