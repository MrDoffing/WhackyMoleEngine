#pragma once
#include "UIComponent.h"
#include "UIGroup.h"
#include "UIRectangle.h"
#include "Text.h"

class UISlider : public UIComponent
{
private:

	std::shared_ptr<UIGroup> m_group;
	std::shared_ptr<Text> m_rangeMinText;
	std::shared_ptr<Text> m_rangeMaxText;
	std::shared_ptr<UIGroup> m_sliderButtonGroup;
	std::shared_ptr<UIRectangle> m_sliderButtonHitbox;
	std::shared_ptr<UIRectangle> m_sliderFrontBar;
	std::shared_ptr<Text> m_valueBoxText;
	UIRect m_sliderFrontBar_fullRect;

	float2 m_dragMouseStartPos;
	float2 m_dragSliderButtonPos;
	bool m_isDragging = false;

	int m_rangeMin = 0;
	int m_rangeMax = 100;

	int m_value = 0;

private:
	void refreshUI() override;

public:

	void setValue(int value);
	int getValue() const;
	void setRange(int min, int max);

	// Returns true if changed value
	bool updateInteraction(float dt);

	UISlider(UIPosition position = UIPosition());
};