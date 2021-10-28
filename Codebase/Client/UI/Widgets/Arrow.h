#pragma once
#include "UIComponent.h"

class Arrow : public UIComponent
{
private:
	D2D1_POINT_2F m_centerPosition;
	float m_rotation;

	float m_currentSize;
	float m_originalSize;

	D2D1_RECT_F m_left;
	D2D1_RECT_F m_right;
	Color m_color;

	//Private functions for updating with the screen size
	void scale() override;
	void update() override;
public:
	Arrow() noexcept;
	virtual ~Arrow() = default;

	void setOpacity(float alpha);
	void setPosition(float x, float y);
	void setRotation(float rotation);
	void setScale(float percentage);

	void render() override;
};