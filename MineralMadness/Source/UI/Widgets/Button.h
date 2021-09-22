#pragma once
#include "UIComponent.h"
#include "Text.h"

// This is the button UI class, It purpose is the handle interaction 
// whenever the player wants to interact with something on screen.
// The button is fully customizable to be any color and size.
class Button : public UIComponent 
{
private:
	// Base objects
	D2D1_RECT_F m_position;
	float m_textPadding;
	Text m_text;

	UINT32 m_buttonBaseColor;
	float m_buttonBaseOpacity;
	UINT32 m_textBaseColor;
	float m_textBaseOpacity;

	// Hover objects
	UINT32 m_buttonHoverColor;
	float m_buttonHoverOpacity;
	UINT32 m_textHoverColor;
	float m_textHoverOpacity;

	// Click objects
	UINT32 m_buttonClickColor;
	float m_buttonClickOpacity;
	UINT32 m_textClickColor;
	float m_textClickOpacity;
public:
	Button() noexcept;
	Button(D2D1_RECT_F buttonPosition, IDWriteTextFormat* format, std::wstring text = L"Text holder", float textPadding = 10.0f) noexcept;
	virtual ~Button() = default;

	bool checkMouseHover();
	bool checkMouseClick();

	void changeBaseColor(UINT32 ButtonHexColor, float ButtonOpacity, UINT32 TextHexColor, float TextOpacity);
	void changeHoverColor(UINT32 ButtonHexColor, float ButtonOpacity, UINT32 TextHexColor, float TextOpacity);
	void changeClickColor(UINT32 ButtonHexColor, float ButtonOpacity, UINT32 TextHexColor, float TextOpacity);

	void changeTextFormat(IDWriteTextFormat* format);
	void ChangeText(std::wstring text);

	D2D1_RECT_F getPosition() const;

	void update() override;
	void render() override;
};

// A button can have 3 stages.
// - base version
// - hover version
// - click version
// 
// A button can look different and have different interactions depending on what stage it is in.
// The minimum you have to give a button is what position it has and what text format it should use.
// Everything else get's set for you, but can then get customized using the various button functions.
//

