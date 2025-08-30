#include "pch.h"
#include "Cursor.h"
#include "IOHandler.h"

void Cursor::refreshUI()
{
	this->m_position.x = static_cast<float>(IO::getMouseCoordinates().x);
	this->m_position.y = static_cast<float>(IO::getMouseCoordinates().y);

	m_mouseDefault->setUIPosition(UIPosition(m_position, m_cursorSize, HorAlign::Left, VerAlign::Top));
	m_mouseClick->setUIPosition(UIPosition(m_position, m_cursorSize, HorAlign::Left, VerAlign::Top));
}

void Cursor::draw(const D2D1::Matrix3x2F& transform)
{
	this->refreshUI();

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
	m_mouseDefault = std::make_shared<SVGLoader>(UIPosition(m_position, m_cursorSize, HorAlign::Left, VerAlign::Top), L"Cursor_Default.svg");
	m_mouseClick = std::make_shared<SVGLoader>(UIPosition(m_position, m_cursorSize, HorAlign::Left, VerAlign::Top), L"Cursor_Click.svg");
}
