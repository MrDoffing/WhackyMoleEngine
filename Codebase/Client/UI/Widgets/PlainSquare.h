#pragma once
#include "UIComponent.h"

class PlainSquare : public UIComponent
{
private:
	D2D1_ROUNDED_RECT m_position;
	WidgetColor m_color;
	float m_roundness;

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

	void setRoundness(float roundness);
	void setColor(WidgetColor color);
	void setColor(UINT32 hexColor);
	void setOpacity(float alpha);

	void toggleOutline(bool render);

	void draw() override;
};