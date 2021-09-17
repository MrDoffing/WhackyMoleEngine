#pragma once
#include "UIComponent.h"
#include "Text.h"

class Slider : public UIComponent
{
private:
	unique_ptr<Text> m_descriptiveText;
	unique_ptr<Text> m_minText;
	unique_ptr<Text> m_maxText;
	unique_ptr<Text> m_currentText;

	D2D1_RECT_F m_filledBox;
	UINT32 m_filledColor;
	float m_filledOpacity;

	D2D1_RECT_F m_sliderBox;
	UINT32 m_sliderColor;
	float m_sliderOpacity;

	D2D1_ELLIPSE m_sliderButton;
	UINT32 m_buttonColor;
	float m_buttonOpacity;

	void updateFilled();
	bool checkMousePosition();
	void onEvent(const Event* e) override;
public:
	Slider(D2D1_RECT_F sliderPosition, std::wstring text = L"Text holder", UINT32 hexColor = 0xffffff, float opacity = 0.5f, float textPadding = 10.0f) noexcept;
	virtual ~Slider() = default;

	void update() override;
	void render() override;
};

