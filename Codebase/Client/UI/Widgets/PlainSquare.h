#pragma once
#include "UIComponent.h"

class PlainSquare : public UIComponent
{
private:
	D2D1_ROUNDED_RECT m_position;
	WidgetColor m_color;
	float m_roundness;

	bool m_renderOutlineFeedback;
	bool m_renderFeedback;
	bool m_clicked;
	bool m_hovering;
	void scale() override;
	void update() override;
public:
	PlainSquare(GridPosition position = GridPosition()) noexcept;
	virtual ~PlainSquare() = default;

	bool checkMouseHover();
	bool checkMouseClick();

	void changeGridposition(GridPosition position);
	void changePosition(float left, float right, float top, float bottom);

	void changeRoundness(float roundness);
	void changeColor(WidgetColor color);
	void changeColor(UINT32 hexColor);
	void changeOpacity(float alpha);

	void render() override;
};