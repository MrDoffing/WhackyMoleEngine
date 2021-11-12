#include "pch.h"
#include "Mouse.h"
#include "IOHandler.h"

void MouseIcon::scale()
{
	// Mouse will not scale
}

void MouseIcon::update()
{
	this->m_position.x = static_cast<float>(IO::getMouseCoordinates().x);
	this->m_position.y = static_cast<float>(IO::getMouseCoordinates().y);

	this->m_mouseCircle = D2D1::Ellipse(
		this->m_position,
		this->m_dotSize,
		this->m_dotSize
	);
}

MouseIcon::MouseIcon() noexcept
{
	this->m_dotSize = 5.0f;
	this->m_position.x = static_cast<float>(IO::getMouseCoordinates().x);
	this->m_position.y = static_cast<float>(IO::getMouseCoordinates().y);

	this->m_mouseCircle = D2D1::Ellipse(
		this->m_position,
		this->m_dotSize,
		this->m_dotSize
	);

	this->m_color.m_color = 0xfbb954;
	this->m_color.m_opacity = 1.0f;
}

void MouseIcon::render()
{
	this->update();

	this->updateBrush(this->m_color.m_color, this->m_color.m_opacity);
	Graphics::getInstance()->get2DdeviceContext()->FillEllipse(this->m_mouseCircle, this->m_brush.Get());
}
