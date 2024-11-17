#pragma once
#include "UIComponent.h"

class PlainSquare : public UIComponent
{
private:
	//Basics
	D2D1_ROUNDED_RECT m_position;
	float m_roundness = 0.0f;

	//Logic
	float m_outlineSize = 2.5f;
	bool m_renderOutline = false;
	bool m_renderOutlineHover = false;
	bool m_renderOutlineClick = false;

	bool m_clicked = false;
	bool m_hovering = false;

	// Color
	WidgetColor m_color;
	WidgetColor m_outlineColor;

	void scale() override;
	void update() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	PlainSquare(GridPosition position = GridPosition()) noexcept;
	virtual ~PlainSquare() = default;

	bool checkMouseHover();
	bool checkMouseClick();

	void setRoundness(float roundness);
	void setColor(UINT32 hexColor);
	void setOpacity(float alpha);
	void setOutlineSize(float size);

	void setOutlineColor(WidgetColor color);
	void setColor(WidgetColor color);

	void setColor(Color color);
	void setOutlineColor(Color color);
	void setHoverColor(Color color);
	void setHoverOutlineColor(Color color);
	void setClickColor(Color color);
	void setClickOutlineColor(Color color);

	void setOutlineRender(bool render);
	void setOutlineRender(bool renderOutline, bool renderHoverOutline, bool renderClickOutline);

	void toggleOutline(bool render);

};