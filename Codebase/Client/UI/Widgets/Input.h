#pragma once
#include "UIComponent.h"
#include "Button.h"
#include "PlainSquare.h"

class Input : public UIComponent 
{
private:
	// The label to tell us what the inputfield is for
	D2D1_RECT_F m_labelBackground;
	std::wstring m_label;

	// Error message in case the player typed something invalid
	D2D1_RECT_F m_errorBackground;
	std::wstring m_errorMessage;
	bool m_renderError;

	// The actual inputfield and text that gets displayed
	PlainSquare m_inputField;
	Text m_input;
	
	// Logic for typing
	bool m_typing;
	std::wstring m_displayedInput;

	Color m_inputColor;
	Color m_emptyInputColor;
	Color m_labelBackgroundColor;
	Color m_errorBackgroundColor;

	void scale() override;
	void draw() override;
	void update() override;

	void processInput();
public:
	Input(GridPosition position = GridPosition(), std::wstring label = L"input") noexcept;
	virtual ~Input() = default;

	std::wstring getInput();
	bool checkInput(float dt);
};