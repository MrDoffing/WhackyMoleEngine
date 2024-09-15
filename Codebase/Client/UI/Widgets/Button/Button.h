#pragma once
#include "..\BaseComponents\UIComponent.h"
#include "Text.h"
#include "Sound.h"

// A button can have 3 stages.
// - base version
// - hover version
// - click version
// 
// A button can look different and have different interactions depending on what stage it is in.
// The minimum you have to give a button is what position it has and what text format it should use.
// Everything else get's set for you, but can then get customized using the various button functions.
class Button : public UIComponent
{
private:
	enum class ButtonState {
		Default,
		Hovered,
		Clicked,
		LENGTH
	};

	// Base objects
	D2D1_ROUNDED_RECT m_position;
	float m_roundness;
	Text m_text;
	Text m_textShadow;
	float m_textPadding;
	float m_currentTextPadding;
	float m_dropShadow;
	float m_buttonOutlineThickness;

	bool m_clicked;
	bool m_scalable;
	bool m_renderRounded;
	bool m_renderDropShadow;
	bool m_hovering;
	bool m_gamepadDown;
	bool m_gamepadHover;

	// Sound
	static std::unique_ptr<Sound> m_hover;
	static std::unique_ptr<Sound> m_click;

	// Color for the objects
	WidgetColor m_buttonColor;
	WidgetColor m_buttonOutlineColor;
	WidgetColor m_textColor;
	WidgetColor m_textShadowColor;

	void scale() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	Button(GridPosition position = GridPosition(), std::shared_ptr<TextFormat> format = std::make_shared<TextFormat>(), std::wstring text = L"Text holder", float textPadding = 10.0f, float roundness = 5.0f) noexcept;
	virtual ~Button() = default;

	bool checkMouseHover();
	bool checkMouseClick();

	void setButtonColor(Color baseColor, Color hoverColor, Color clickColor);
	void setButtonOutlineColor(Color baseColor, Color hoverColor, Color clickColor);
	void setTextColor(Color baseColor, Color hoverColor, Color clickColor);
	void setTextShadowColor(Color baseColor, Color hoverColor, Color clickColor);


	void setAbsolutePosition(float left, float right, float top, float bottom);
	void setTextFormat(std::shared_ptr<TextFormat> format);

	void setText(std::wstring text);
	void setScalable(bool scalable);

	void displayTextDropShadow(bool display);
	void displayRoundedButtonCorners(bool display);

	void setButtonOutlineThickness(float thickness = 1.f);
	void setGamepadDown(bool gpDown);
	void setGamepadHover(bool gpHover);

	std::wstring getText() const;
	AbsolutePosition getPosition();
	void update() override;
};

