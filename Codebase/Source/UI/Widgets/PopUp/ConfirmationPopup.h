#pragma once

class ConfirmationPopup : public UIComponent
{
private:
	std::shared_ptr<UIGroup> m_UIRoot;

	std::shared_ptr<UIRectangle> m_screenShadow;
	std::shared_ptr<UIRectangle> m_background;
	std::shared_ptr<UIShape> m_frame;
	const float m_borderPadding = 30.0f;

	const float m_textPadding = 20.0f;
	std::shared_ptr<Text> m_text;

	std::shared_ptr<UIButton> m_yesButton;
	std::shared_ptr<UIButton> m_noButton;

	const float m_fontSize = 32.0f;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:

	ConfirmationPopup(std::wstring text, float2 popUpSize = float2(800.0f, 300.0f));
	virtual ~ConfirmationPopup() = default;

	void updateButtons(double dt);

	void setText(std::wstring text);
	std::wstring getText() const;
	void setTextFormat(std::shared_ptr<TextFormat> format);

	bool isYesButtonPressed() const;
	bool isNoButtonPressed() const;

	void setYesButtonPressed(bool pressed);
	void setNoButtonPressed(bool pressed);
};

