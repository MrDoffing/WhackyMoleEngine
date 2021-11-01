#include "pch.h"
#include "PlainSquare.h"

void PlainSquare::scale()
{
}

void PlainSquare::update()
{
}

PlainSquare::PlainSquare(GridPosition position) noexcept
{
	this->m_clicked = false;
	this->m_hovering = false;
	this->m_roundness = 0.0f;
	this->m_gridPosition = position;
	this->m_position = D2D1::RoundedRect(this->m_gridPosition.getPosition(), this->m_roundness * this->m_currentScale, this->m_roundness * this->m_currentScale);
}

bool PlainSquare::checkMouseHover()
{
	return IO::get()->getMouseCoordinates().x > m_position.rect.left
		&& IO::get()->getMouseCoordinates().x < m_position.rect.right
		&& IO::get()->getMouseCoordinates().y > m_position.rect.top
		&& IO::get()->getMouseCoordinates().y < m_position.rect.bottom
		&& IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE;
}

bool PlainSquare::checkMouseClick()
{
	this->m_hovering = checkMouseHover();
	// Player clicked the button once and now released it,
	// Player has clicked the button
	if (IO::get()->mouseReleased(IO::MouseButton::LEFT) && checkMouseHover() && m_clicked)
	{
		m_clicked = false;
		return true;
	}
	// Player clicked the button put released it somewhere else,
	// Player did not push the button
	else if (IO::get()->mouseReleased(IO::MouseButton::LEFT) && !checkMouseHover())
	{
		m_clicked = false;
	}
	// Player is only holding down the button,
	// That does not mean they have clicked on it
	else if (IO::get()->mousePressed(IO::MouseButton::LEFT) && checkMouseHover())
	{
		m_clicked = true;
	}

	return false;
}

void PlainSquare::changeRoundness(float roundness)
{

}

void PlainSquare::changeColor(UINT32 hexColor)
{
}

void PlainSquare::changeOpacity(float alpha)
{
}

void PlainSquare::render()
{
}
