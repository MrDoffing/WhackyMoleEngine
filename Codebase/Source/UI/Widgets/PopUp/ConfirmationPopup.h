#pragma once

class ConfirmationPopup : public UIComponent
{
private:
	std::shared_ptr<UIGroup> m_root;

	std::shared_ptr<UIRectangle> m_screenShadow;
	std::shared_ptr<UIRectangle> m_background;
	std::shared_ptr<UIShape> m_frame;

	float2 m_popUpSize = float2(500.0f, 200.0f);
	const float m_borderPadding = 30.0f;
	const float m_textPadding = 20.0f;
	float2 m_textArea = float2(460.0f, 80.0f);

	const float m_buttonRoundness = 12.5f;
	const float m_buttonShadow = 10.f;
	const float2 m_buttonSize = float2(120.0f, 50.0f);

	std::shared_ptr<TextFormat> m_TextFormat;
	std::shared_ptr<TextFormat> m_buttonTextFormat;
	std::shared_ptr<Text> m_text;
	std::shared_ptr<UIButton> m_yesButton;
	std::shared_ptr<UIButton> m_noButton;

	const float m_fontSize = 32.0f;
	void refreshUI() override;
public:

	ConfirmationPopup(std::wstring text, float2 popUpSize = float2(800.0f, 300.0f));
	virtual ~ConfirmationPopup() = default;

	void updateButtons(float dt);

	void setText(std::wstring text);
	std::wstring getText() const;
	void setTextFormat(std::shared_ptr<TextFormat> format);

	bool isYesButtonPressed() const;
	bool isNoButtonPressed() const;

	void setYesButtonPressed(bool pressed);
	void setNoButtonPressed(bool pressed);
};

