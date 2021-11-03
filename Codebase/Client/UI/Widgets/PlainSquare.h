#pragma once
#include "UIComponent.h"

class PlainSquare : public UIComponent
{
private:
	D2D1_ROUNDED_RECT m_position;
	WidgetColor m_color;
	float m_roundness;

	D2D1_POINT_2F m_centerPosition;
	float m_skewAxisY;
	float m_skewAxisX;

	float m_outlineWidth;
	bool m_renderOutline;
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

	void changeSkewAngle(float degreeInX, float degreeInY);
	void changeRoundness(float roundness);
	void changeColor(WidgetColor color);
	void changeColor(UINT32 hexColor);
	void changeOpacity(float alpha);
	void toggleOutline(bool render);

	void render() override;
};