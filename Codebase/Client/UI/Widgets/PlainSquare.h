#pragma once
#include "UIComponent.h"

class PlainSquare : public UIComponent
{
private:
	D2D1_ROUNDED_RECT m_position;
	WidgetColor m_color;

	float m_roundness;

	bool m_clicked;
	bool m_hovering;
	void scale() override;
	void update() override;
public:
	PlainSquare(GridPosition position = GridPosition()) noexcept;
	virtual ~PlainSquare() = default;

	bool checkMouseHover();
	bool checkMouseClick();

	void changeRoundness(float roundness);
	void changeColor(UINT32 hexColor);
	void changeOpacity(float alpha);

	void render() override;
};