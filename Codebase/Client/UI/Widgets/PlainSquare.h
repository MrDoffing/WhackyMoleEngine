#pragma once
#include "UIComponent.h"

class PlainSquare : public UIComponent
{
private:
	D2D1_ROUNDED_RECT m_position;
	float m_roundness;

	float m_outlineWidth;
	bool m_renderOutline;
	bool m_renderOutlineFeedback;
	bool m_renderFeedback;
	bool m_clicked;
	bool m_hovering;

	WidgetColor m_color;
	WidgetColor m_outlineColor;

	void scale() override;
	void update() override;
public:
	PlainSquare(GridPosition position = GridPosition()) noexcept;
	virtual ~PlainSquare() = default;

	bool checkMouseHover();
	bool checkMouseClick();

	void setRoundness(float roundness);
	void setColor(UINT32 hexColor);
	void setOpacity(float alpha);

	void setOutlineColor(WidgetColor color);
	void setColor(WidgetColor color);

	void setColor(Color color);
	void setOutlineColor(Color color);
	void setHoverColor(Color color);
	void setHoverOutlineColor(Color color);
	void setClickColor(Color color);
	void setClickOutlineColor(Color color);

	void toggleOutline(bool render);

	void draw() override;
};