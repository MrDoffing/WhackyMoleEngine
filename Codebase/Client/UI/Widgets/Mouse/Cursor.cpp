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

void Cursor::draw(const D2D1::Matrix3x2F& transform)
{
	this->update();

	this->setBrush(this->m_outline.m_color, this->m_outline.m_opacity);
	Graphics2D::DrawEllipse(this->m_mouseCircle, this->m_brush.Get(), 4.0f);


	if(IO::get()->mouseDown(IO::get()->LEFT) || IO::get()->mouseDown(IO::get()->RIGHT) || IO::get()->mouseDown(IO::get()->MIDDLE))
	{
		this->setBrush(this->m_clickColor.m_color, this->m_clickColor.m_opacity);
	}
	else
	{
		this->setBrush(this->m_color.m_color, this->m_color.m_opacity);
	}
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
	this->m_clickColor.m_color = 0xfb6b1d;
	this->m_clickColor.m_opacity = 1.0f;
	this->m_outline.m_color = 0xffffff;
	this->m_outline.m_opacity = 1.0f;
}
