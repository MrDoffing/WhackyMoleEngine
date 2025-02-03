#pragma once
#include "UIComponent.h"
#include "Button.h"
#include "Text.h"
#include "CountDownTimer.h"

// This is the slider class, it will create and manage any type of slider.
// For now it works from 0-100%, but this can in theory be readjusted fairly easily.
// It is fully customisable.
class Slider : public UIComponent
{
private:
	// Text objects
	std::unique_ptr<Text> m_descriptiveText;
	std::unique_ptr<Text> m_currentText;
	std::unique_ptr<Text> m_minText;
	std::unique_ptr<Text> m_maxText;
	float m_textDistance;
	float m_currentTextDistance;

	// Slider logic and values
	float m_currentPercentage;
	float m_range;
	float m_sliderValue;
	float m_minValue;
	float m_maxValue;
	bool m_mouseHolding;
	float m_buttonWidth;
	float m_sliderWidth;
	float m_sliderHeight;
	bool m_hovering;
	bool m_showHoverText;

	// Base objects
	std::unique_ptr<Button> m_sliderButton;
	D2D1_ROUNDED_RECT m_sliderBox;
	D2D1_ROUNDED_RECT m_filledBox;
	Color m_filledColor;
	Color m_sliderColor;

	// Private updating functions
	void updateFilledBox();
	void updateCurrentValue();
	void updateButton();
	void updateSliderText();

	// Sound
	static std::unique_ptr<Sound> m_sliderTick;

	void scale() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	Slider(GridPosition position = GridPosition(),
		std::shared_ptr<TextFormat> descriptiveFormat = std::make_shared<TextFormat>(),
		std::shared_ptr<TextFormat> sliderFormat = std::make_shared<TextFormat>(),
		std::wstring text = L"Text holder", 
		float minValue = 0.0f, 
		float maxValue = 100.0f,
		float currentValue = 50.0f,
		float textDistanceToSlider = 200.0f
	) noexcept;
	virtual ~Slider() = default;

	bool checkMouseHover();
	// Returns true then player is done with using slider slider, otherwise returns false.
	bool checkMouseHold();

	void setSliderColor(Color baseColor);
	void setFilledSliderColor(Color baseColor);
	void setButtonColor(Color baseColor, Color hoverColor, Color clickColor);
	void setText(std::wstring text);
	void setCurrentValue(float value);
	void setSliderBoundries(float min, float max);
	void setShowHoverText(bool state);

	float getSliderValue() const;
	D2D1_RECT_F getPosition() const;
	float getSliderMaxValue() const;
	float getSliderMinValue() const;

	void update() override;
};

