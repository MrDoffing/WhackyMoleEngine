#pragma once

class UIKey : public UIComponent {
private:
	//smoother layout and movement of UI
	std::shared_ptr<UIGroup> m_UIRoot;

	//For size testing only atm
	enum { 
		LARGE = 2, //90, 90
		MEDIUM = 1, //65, 65
		SMALL = 0 //40, 40
	};

	//XBOX
	const float2 m_XboxABXYNormal = float2(100.0f, 110.0f);
	const float2 m_XboxABXYPressed = float2(100.0f, 100.0f);

	const float2 m_XboxDpadLRNormal = float2(115.0f,110.0f);		//left & Right Dpad
	const float2 m_XboxDpadLRPressed = float2(111.5f,110.0f);		//left & Right Dpad
	const float2 m_XboxDpadBNormal = float2(110.0f, 110.0f);
	const float2 m_XboxDpadBPressed = float2(110.0f, 110.0f);
	const float2 m_XboxDpadTNormal = float2(110.0f, 115.0f);
	const float2 m_XboxDpadTPressed = float2(110.0f, 111.5f);

	const float2 m_XboxLBRBNormal = float2(153.8f, 97.7f);
	const float2 m_XboxLBRBPressed = float2(151.3f, 90.1f);

	const float2 m_XboxLTRTNormal = float2(153.8f, 97.7f);
	const float2 m_XboxLTRTPressed = float2(151.3f, 90.1f);

	const float2 m_XboxLSRSNormal = float2(153.8f, 97.7f); //Stick

	//PLAYSTATION
	//TODO

	//SWITCH
	//TODO

	//KEYBOARD
	const float2 m_KeyboardKeyNormal = float2(153.8f, 97.7f);
	const float2 m_KeyboardKeyPressed = float2(151.3f, 90.1f);

	const float2 m_KeyboardKeyLongNormal = float2(153.8f, 97.7f);
	const float2 m_KeyboardKeyLongPressed = float2(151.3f, 90.1f);

	const float2 m_KeyboardEnterNormal = float2(153.8f, 97.7f);
	const float2 m_KeyboardEnterPressed = float2(151.3f, 90.1f);

	const float2 m_KeyboardSpaceNormal = float2(153.8f, 97.7f);
	const float2 m_KeyboardSpacePressed = float2(151.3f, 90.1f);

	const float m_keyFontSize = 14.0f;
	std::shared_ptr<Text> m_keyText;

	//MOUSE
	const float2 m_MouseNormal = float2(153.8f, 97.7f);
	const float2 m_MousePressed = float2(151.3f, 90.1f);

	//Base
	std::shared_ptr<SVGLoader> m_keyNormal;
	std::shared_ptr<SVGLoader> m_keyPressed;
public:
	UIKey() noexcept;
	virtual ~UIKey() = default;

	void setKey(Controls::ControlFunction function);
	void updateKey(double dt);
};

