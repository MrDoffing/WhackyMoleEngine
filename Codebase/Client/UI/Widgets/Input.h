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
	D2D1_RECT_F m_bottomBackground;
	float m_bottomBarHeight = 5.0f;
	Text m_message;
	bool m_renderError = false;
	bool m_renderWarning = false;

	// The actual inputfield and text that gets displayed
	PlainSquare m_inputField;
	Text m_input;
	bool m_empty = true;
	float m_textPadding = 5.0f;
	
	// Logic for typing
	bool m_typing = false;
	std::wstring m_displayedInput;
	int m_inputLimit = 13;

	Color m_inputColor;
	Color m_emptyInputColor;
	Color m_labelBackgroundColor;
	Color m_errorBackgroundColor;
	Color m_warningBackgroundColor;
	WidgetColor m_feedbackColor;

	void turnOffMessageRender();
	void drawMouseCaret();
	void scale() override;
	void draw() override;
	void update() override;

	void updateCaret(float dt);
	void processMouseInput();
	void processInput();
public:
	Input(GridPosition position = GridPosition(), std::wstring label = L"input") noexcept;
	virtual ~Input() = default;

	void setWarning(std::wstring warning);
	void setError(std::wstring error);
	std::wstring getInput();
	bool checkInput(float dt);
};