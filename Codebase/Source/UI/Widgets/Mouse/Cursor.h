#pragma once
#include "UIComponent.h"
#include "SVGLoader.h"

class Cursor : public UIComponent
{
private:
	float2 m_position;
	float2 m_cursorSize = float2(25.0f, 30.5f);
	std::shared_ptr<SVGLoader> m_mouseDefault;
	std::shared_ptr<SVGLoader> m_mouseClick;

	void scale() override;
	void update() override;
	void draw(const D2D1::Matrix3x2F& transform) override;
public:
	Cursor() noexcept;
	virtual ~Cursor() = default;
};