#pragma once
#include "UIComponent.h"
#include "Text.h"

// This is the slider class, it will create and manage any type of slider.
class Slider : public UIComponent
{
private:
	std::unique_ptr<Text> m_descriptiveText;
	std::unique_ptr<Text> m_minText;
	std::unique_ptr<Text> m_maxText;
	std::unique_ptr<Text> m_currentText;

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
	Slider(D2D1_RECT_F sliderPosition, std::wstring textDescription = L"Text holder") noexcept;
	virtual ~Slider() = default;

	void update() override;
	void render() override;
};

