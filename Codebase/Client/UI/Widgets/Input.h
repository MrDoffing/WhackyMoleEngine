#pragma once
#include "UIComponent.h"
#include "Button.h"
#include "PlainSquare.h"

class Input : public UIComponent 
{
private:
	// The label to tell us what the inputfield is for
	D2D1_RECT_F m_labelBackground;
	float m_labelBarHeight = 20.0f;
	Text m_label;

	// Error message in case the player typed something invalid
	D2D1_RECT_F m_errorBackground;
	float m_errorBarHeight = 5.0f;
	Text m_errorMessage;
	bool m_renderError = true;

	// The actual inputfield and text that gets displayed
	PlainSquare m_inputField;
	Text m_input;
	bool m_empty = true;
	float m_textPadding = 5.0f;
	
	// Logic for typing
	bool m_typing = false;
	std::wstring m_displayedInput;

	Color m_inputColor;
	Color m_emptyInputColor;
	Color m_labelBackgroundColor;
	Color m_errorBackgroundColor;
	WidgetColor m_feedbackColor;

	void drawMouseCaret();
	void scale() override;
	void draw() override;
	void update() override;

	void processInput();
public:
	Input(GridPosition position = GridPosition(), std::wstring label = L"input") noexcept;
	virtual ~Input() = default;

	void setError(std::wstring error, bool render);
	std::wstring getInput();
	bool checkInput(float dt);
};