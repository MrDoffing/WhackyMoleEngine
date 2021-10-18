#pragma once
#include "UIComponent.h"
#include "Text.h"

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
	// Base objects
	D2D1_ROUNDED_RECT m_position;
	float m_textPadding;
	float m_currentTextPadding;
	float m_dropShadow;
	Text m_text;
	Text m_textShadow;
	bool m_clicked;
	bool m_scalable;
	bool m_renderRounded;
	bool m_renderDropShadow;

	// Color for the objects
	WidgetColor m_buttonColor;
	WidgetColor m_textColor;
	WidgetColor m_textShadowColor;
public:
	Button(GridPosition position = GridPosition(0.f, 0.f, 0.f, 0.f), std::shared_ptr<TextFormat> format = std::make_shared<TextFormat>(), std::wstring text = L"Text holder", float textPadding = 10.0f, float roundness = 5.0f) noexcept;
	//Button(GridPosition position = GridPosition(0.f, 0.f, 0.f, 0.f), IDWriteTextFormat* format = nullptr, std::wstring text = L"Text holder", float textPadding = 10.0f, float roundness = 5.0f) noexcept;
	virtual ~Button() = default;

	bool checkMouseHover();
	bool checkMouseClick();

	void changeButtonColor(Color baseColor, Color hoverColor, Color clickColor);
	void changeTextColor(Color baseColor, Color hoverColor, Color clickColor);
	void changeTextShadowColor(Color baseColor, Color hoverColor, Color clickColor);
	void changeGridPositionType(GRID_POSITION_TYPE positionType);
	void changeButtonPosition(float left, float right, float top, float bottom, float roundness);
	void changeTextPosition(float left, float right, float top, float bottom);
	void changeTextFormat(std::shared_ptr<TextFormat> format);
	void changeText(std::wstring text);
	void changeScalable(bool scalable);

	void displayTextDropShadow(bool display);
	void displayRoundedButtonCorners(bool display);

	std::wstring getText() const;
	AbsolutePosition getPosition();

	void scale() override;
	void update() override;
	void render() override;
};

