#pragma once
#include "UIComponent.h"

class DepositIcon : public UIComponent
{
private:
	D2D1_POINT_2F m_centerPosition;
	float m_rotation;

	float m_currentSize;
	float m_originalSize;

	D2D1_RECT_F m_icon;
	Color m_color;

	void scale() override;
	void update() override;
public:
	DepositIcon() noexcept;
	virtual ~DepositIcon() = default;

	void setOpacity(float alpha);
	void setPosition(float x, float y);
	void setRotation(float rotation);
	void setScale(float percentage);

	void render() override;
};
