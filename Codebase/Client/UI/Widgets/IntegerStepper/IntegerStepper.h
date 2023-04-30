#pragma once
#include "UIComponent.h"
#include "Text.h"
#include "Button.h"

class IntegerStepper : public UIComponent
{
private:
	std::shared_ptr<Text> m_descriptor;
	std::shared_ptr<Text> m_textValue;
	D2D1_RECT_F m_backgroundRect;
	Color m_backgroundColor = Color(0x6b3e75, 1.f);
	Color m_backgroundOutlineColor = Color(0x9a59a8, 1.f);
	std::shared_ptr<Button> m_incrementButton;
	std::shared_ptr<Button> m_decrementButton;

	const float OUTLINE_THICKNESS = 2.f;
	const float PADDING = 10;
	const float BACKGROUND_ROUNDING = 5.f;

	float m_descriptionOffset;
	int m_value;
	int m_maxValue;
	int m_minValue;

private:
	void onRectChange(const D2D1_RECT_F& rect) override;
	void draw(const D2D1::Matrix3x2F& transform) override;

public:
	int getValue() const;
	void setValue(int value);

	void updateInteraction();

	IntegerStepper(
		GridPosition position, 
		std::shared_ptr<TextFormat> descriptorTextformat, 
		std::wstring description, 
		int defaultValue = 0, 
		int minValue = 0, 
		int maxValue = 9,
		float descriptionOffset = 150
	);
};