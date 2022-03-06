#include "pch.h"
#include "Cursor.h"
#include "IOHandler.h"

void Cursor::scale()
{
	// Mouse will not scale
}

void Cursor::update()
{
	this->m_position.x = static_cast<float>(IO::getMouseCoordinates().x);
	this->m_position.y = static_cast<float>(IO::getMouseCoordinates().y);

	this->m_mouseCircle = D2D1::Ellipse(
		this->m_position,
		this->m_dotSize,
		this->m_dotSize
	);
}

void Cursor::draw()
{
	this->update();
	this->setBrush(this->m_color.m_color, this->m_color.m_opacity);
	Graphics2D::FillEllipse(this->m_mouseCircle, this->m_brush.Get());
}

Cursor::Cursor() noexcept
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
