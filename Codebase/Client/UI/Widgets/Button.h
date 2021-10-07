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
	float m_dropShadow;
	std::unique_ptr<Text> m_text;
	std::unique_ptr<Text> m_textShadow;
	bool m_clicked;
	bool m_renderRounded;
	bool m_renderDropShadow;

	// Color for the objects
	std::unique_ptr<WidgetColor> m_buttonColor;
	std::unique_ptr<WidgetColor> m_textColor;
	std::unique_ptr<WidgetColor> m_textShadowColor;
public:
	Button(GridPosition position, IDWriteTextFormat* format, std::wstring text = L"Text holder", float textPadding = 10.0f, float roundness = 5.0f) noexcept;
	virtual ~Button() = default;

	bool checkMouseHover();
	bool checkMouseClick();

	void changeButtonColor(Color baseColor, Color hoverColor, Color clickColor);
	void changeTextColor(Color baseColor, Color hoverColor, Color clickColor);
	void changeTextShadowColor(Color baseColor, Color hoverColor, Color clickColor);

	void changeButtonPosition(D2D1_RECT_F buttonPosition, float roundness);
	void changeButtonPosition(GridPosition buttonPosition, float roundness);
	void changeTextPosition(D2D1_RECT_F TextPosition);
	void changeTextPosition(GridPosition TextPosition);
	void changeTextFormat(IDWriteTextFormat* format);
	void changeText(std::wstring text);

	void displayTextDropShadow(bool display);
	void displayRoundedButtonCorners(bool display);

	std::wstring getText() const;
	D2D1_RECT_F getPosition() const;

	void scale() override;
	void update() override;
	void render() override;
};

