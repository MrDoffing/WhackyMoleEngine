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
	enum ButtonSize {
		LARGE = 3, 
		MEDIUM = 2, 
		SMALL = 1, 
		DEFAULT = 0	
	};

private:
	//smoother layout and movement of UI
	std::shared_ptr<UIGroup> m_UIRoot;

	//KEYBOARD ONLY
	float m_keyFontSize;
	std::shared_ptr<TextFormat> m_keyboardFormat;
	std::shared_ptr<Text> m_keyTextNormal;
	std::shared_ptr<Text> m_keyTextPressed;

	//Base
	std::shared_ptr<SVGLoader> m_keyNormal;
	std::shared_ptr<SVGLoader> m_keyPressed;

	//Controls::ControllerType m_controller;
	std::wstring m_controllerType;
	std::wstring m_binding;
	Controls::ControlFunction m_function;
	ConsoleType m_console;
	keyIcon::ButtonSize m_size;
	float2 m_position;

	keyInfo setErrorIcon(keyInfo& key);
	keyInfo findMouseIcon(keyInfo &key, std::wstring binding);
	keyInfo findKeyboardIcon(keyInfo& key, std::wstring binding);
	keyInfo findXboxIcon(keyInfo& key, std::wstring binding);
	keyInfo findPlaystationIcon(keyInfo& key, std::wstring binding);		//We do not have any icons for this yet
	keyInfo findSwitchIcon(keyInfo& key, std::wstring binding);			//We do not have any icons for this yet

	void refreshUI() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
	float calcuateSize(keyIcon::ButtonSize size, float current);
public:
	keyIcon(float2 position, keyIcon::ButtonSize size, Controls::ControlFunction function, ConsoleType type) noexcept;
	virtual ~keyIcon() = default;

	void setOpacity(float alpha);
	float2 getIconSize() const;
	void setControlFunction(Controls::ControlFunction function);
	void setKey();
	void updateKey();
};

