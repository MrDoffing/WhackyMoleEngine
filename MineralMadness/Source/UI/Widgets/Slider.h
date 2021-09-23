#pragma once
#include "UIComponent.h"
#include "Text.h"

// This is the slider class, it will create and manage any type of slider.
// For now it works from 0-100%, but this can in theory be readjusted fairly easily.
// It is fully customisable.
class Slider : public UIComponent
{
private:
	std::unique_ptr<Text> m_descriptiveText;
	std::unique_ptr<Text> m_minText;
	std::unique_ptr<Text> m_maxText;
	std::unique_ptr<Text> m_currentText;
	float m_textdistanceToslider;

	D2D1_RECT_F m_filledBox;
	UINT32 m_filledColor;
	float m_filledOpacity;

	D2D1_RECT_F m_sliderBox;
	UINT32 m_sliderColor;
	float m_sliderOpacity;

	D2D1_ELLIPSE m_sliderButton;
	UINT32 m_buttonColor;
	float m_buttonOpacity;

	UINT calculateCurrentValue();
	bool checkMouseOnButton();
	void updateFilled();
	void updateButton();
public:
	Slider(D2D1_RECT_F sliderPosition, IDWriteTextFormat* descriptiveFormat, IDWriteTextFormat* sliderFormat, std::wstring text = L"Text holder", float textDistanceToSlider = 200.0f) noexcept;
	virtual ~Slider() = default;

	bool checkMouseHover();
	bool checkMouseHold();

	void changeBaseColor(UINT32 sliderHexColor, float sliderOpacity, UINT32 textHexColor, float textOpacity);
	void changeFilledColor(UINT32 ButtonHexColor, float ButtonOpacity);

	void changeDescriptiveTextFormat(IDWriteTextFormat* format);
	void changeSliderTextFormat(IDWriteTextFormat* format);
	void ChangeText(std::wstring text);

	D2D1_RECT_F getPosition() const;

	void update() override;
	void render() override;
};

