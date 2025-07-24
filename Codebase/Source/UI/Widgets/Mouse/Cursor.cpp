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

	m_mouseDefault->setGridPosition(GridPosition(m_position, m_cursorSize, HorAlign::Center, VerAlign::Top));
	m_mouseClick->setGridPosition(GridPosition(m_position, m_cursorSize, HorAlign::Center, VerAlign::Top));
}

void Cursor::draw(const D2D1::Matrix3x2F& transform)
{
	this->update();

	if(IO::get()->mouseDown(IO::get()->LEFT) || IO::get()->mouseDown(IO::get()->RIGHT) || IO::get()->mouseDown(IO::get()->MIDDLE))
	{
		m_mouseClick->render();
	}
	else
	{
		m_mouseDefault->render();
	}

}

Cursor::Cursor() noexcept
{
	m_position = float2(static_cast<float>(IO::getMouseCoordinates().x), static_cast<float>(IO::getMouseCoordinates().y));
	m_mouseDefault = std::make_shared<SVGLoader>(GridPosition(m_position, m_cursorSize, HorAlign::Center, VerAlign::Top), L"Cursor_Default.svg");
	m_mouseClick = std::make_shared<SVGLoader>(GridPosition(m_position, m_cursorSize, HorAlign::Center, VerAlign::Top), L"Cursor_Click.svg");
}
