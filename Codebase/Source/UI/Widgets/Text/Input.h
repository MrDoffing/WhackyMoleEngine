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
	std::shared_ptr<PlainSquare> m_inputField;
	Text m_input;
	bool m_empty = true;
	float m_textPadding = 5.0f;
	float m_textInputHeight = 30.0f;
	
	// Logic for typing
	bool m_typing = false;
	std::wstring m_displayedInput;
	int m_inputLimit = 13;			//Temp solution as anything more complicated would take time
	float m_inputTimer = 0.5f;

	// Logic for caret
	float m_cadetTimer = 1.0f;
	UINT32 m_caretPositon = UINT32_MAX;
	UINT32 m_textPositon = UINT32_MAX;
	bool m_renderCadet = true;
	float m_caretX = 0.0f;
	float m_caretY = 0.0f;
	DWRITE_HIT_TEST_METRICS m_caretPositionMetrics;

	//Options
	bool m_renderLabel = true;

	// Color
	Color m_inputColor;
	Color m_typingColor;
	Color m_emptyInputColor;
	Color m_labelBackgroundColor;
	Color m_errorBackgroundColor;
	Color m_warningBackgroundColor;
	WidgetColor m_feedbackColor;

	void resetCadetTimer();
	void turnOffMessageRender();
	void drawCaret();
	void scale() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
	void update() override;

	void updateInputFeedback(bool remove);
	void updateCaretPosition();
	void updateCaretBlink(float dt);
	void processMouseInput();
	void processInput();
public:
	Input(GridPosition position = GridPosition(), std::wstring label = L"input", float textScale = 1.0f) noexcept;
	virtual ~Input() = default;

	void setWarning(std::wstring warning);
	void setError(std::wstring error);
	void setInput(std::wstring text);
	std::wstring getInput();
	bool checkInput(float dt);

	void setRenderLabel(bool state);
	void setInputLimit(int limit);
};