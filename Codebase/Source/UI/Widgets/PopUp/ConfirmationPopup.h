#pragma once

class ConfirmationPopup : public UIComponent
{
private:
	std::shared_ptr<UIGroup> m_UIRoot;

	std::shared_ptr<UIShape> m_frame;
	std::shared_ptr<UIRectangle> m_shadow;
	std::shared_ptr<UIRectangle> m_background;
	float2 m_backgroundSize;

	std::shared_ptr<Text> m_text;

	std::shared_ptr<UIButton> m_yesButton;
	std::shared_ptr<UIButton> m_noButton;
	const float2 buttonSize = float2(120.0f, 50.0f);

	void draw(const D2D1::Matrix3x2F& transform) override;

public:

	ConfirmationPopup(std::wstring text, float2 size = float2(800.0f, 600.0f));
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

