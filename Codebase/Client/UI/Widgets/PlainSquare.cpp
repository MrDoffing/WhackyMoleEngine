#include "pch.h"
#include "PlainSquare.h"
#include "GamePadHandler.h"

void PlainSquare::scale()
{
	this->m_gridPosition.scaleWidget(this->m_currentScale);
	this->update();
}

void PlainSquare::update()
{
	this->m_position = D2D1::RoundedRect(this->m_gridPosition.getPosition(), this->m_roundness * this->m_currentScale, this->m_roundness * this->m_currentScale);
}

void PlainSquare::draw()
{
	// render based on what type of feedback stage the plain square is in
	if (this->m_clicked)
	{
		this->setBrush(m_color.getClickColor().m_color, m_color.getClickColor().m_opacity);
		Graphics::getInstance()->get2DdeviceContext()->FillRoundedRectangle(this->m_position, m_brush.Get());
		if (this->m_renderOutline)
		{
			this->setBrush(m_outlineColor.getClickColor().m_color, m_outlineColor.getClickColor().m_opacity);
			Graphics::getInstance()->get2DdeviceContext()->DrawRoundedRectangle(this->m_position, m_brush.Get(), this->m_outlineSize);
		}
	}
	else if (this->m_hovering)
	{
		this->setBrush(m_color.getHoverColor().m_color, m_color.getHoverColor().m_opacity);
		Graphics::getInstance()->get2DdeviceContext()->FillRoundedRectangle(this->m_position, m_brush.Get());
		if (this->m_renderOutline)
		{
			this->setBrush(m_outlineColor.getHoverColor().m_color, m_outlineColor.getHoverColor().m_opacity);
			Graphics::getInstance()->get2DdeviceContext()->DrawRoundedRectangle(this->m_position, m_brush.Get(), this->m_outlineSize);
		}
	}
	else
	{
		this->setBrush(m_color.getBaseColor().m_color, m_color.getBaseColor().m_opacity);
		Graphics::getInstance()->get2DdeviceContext()->FillRoundedRectangle(this->m_position, m_brush.Get());
		if (this->m_renderOutline)
		{
			this->setBrush(m_outlineColor.getBaseColor().m_color, m_outlineColor.getBaseColor().m_opacity);
			Graphics::getInstance()->get2DdeviceContext()->DrawRoundedRectangle(this->m_position, m_brush.Get(), this->m_outlineSize);
		}
	}
}

PlainSquare::PlainSquare(GridPosition position) noexcept
{
	this->m_gridPosition = position;
	this->m_position = D2D1::RoundedRect(this->m_gridPosition.getPosition(), this->m_roundness * this->m_currentScale, this->m_roundness * this->m_currentScale);
	this->m_hitbox = this->m_position.rect;
	this->m_color = WidgetColor(Color(0x905ea9, 1.0f), Color(0xa884f3, 1.0f), Color(0x6b3e75, 1.0f));
	this->m_outlineColor = WidgetColor(Color(0xffffff, 1.0f), Color(0xffffff, 1.0f), Color(0xffffff, 1.0f));
}

bool PlainSquare::checkMouseHover()
{
	return IO::get()->getMouseCoordinates().x > m_hitbox.left
		&& IO::get()->getMouseCoordinates().x < m_hitbox.right
		&& IO::get()->getMouseCoordinates().y > m_hitbox.top
		&& IO::get()->getMouseCoordinates().y < m_hitbox.bottom
		&& IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE;
}

bool PlainSquare::checkMouseClick()
{
	this->m_hovering = checkMouseHover();
	// Player clicked the square once and now released it,
	// Player has clicked it
	if ((IO::get()->mouseReleased(IO::MouseButton::LEFT) || GP::getInstance()->gamePadReleased(GamePadButton::A)) && checkMouseHover() && m_clicked)
	{
		m_clicked = false;
		return true;
	}
	// Player clicked the square put released it somewhere else,
	// Player did not push it
	else if ((IO::get()->mouseReleased(IO::MouseButton::LEFT) || GP::getInstance()->gamePadReleased(GamePadButton::A)) && !checkMouseHover())
	{
		m_clicked = false;
	}
	// Player is only holding down the square,
	// That does not mean they have clicked on it
	else if ((IO::get()->mousePressed(IO::MouseButton::LEFT) || GP::getInstance()->gamePadPressed(GamePadButton::A)) && checkMouseHover())
	{
		m_clicked = true;
	}

	return false;
}

void PlainSquare::setRoundness(float roundness)
{
	this->m_roundness = roundness;
	this->update();
}

void PlainSquare::setOutlineColor(WidgetColor color)
{
	this->m_outlineColor = color;
}

void PlainSquare::setColor(WidgetColor color)
{
	this->m_color = color;
}

void PlainSquare::setColor(Color color)
{
	this->m_color.setBaseColor(color);
}

void PlainSquare::setOutlineColor(Color color)
{
	this->m_outlineColor.setBaseColor(color);
}

void PlainSquare::setHoverColor(Color color)
{
	this->m_color.setHoverColor(color);
}

void PlainSquare::setHoverOutlineColor(Color color)
{
	this->m_outlineColor.setHoverColor(color);
}

void PlainSquare::setClickColor(Color color)
{
	this->m_color.setClickColor(color);
}

void PlainSquare::setClickOutlineColor(Color color)
{
	this->m_outlineColor.setClickColor(color);
}

void PlainSquare::setColor(UINT32 hexColor)
{
	this->m_color.setBaseColor(Color(hexColor, this->m_color.getBaseColor().m_opacity));
}

void PlainSquare::setOpacity(float alpha)
{
	this->m_color.setBaseColor(Color(this->m_color.getBaseColor().m_color, alpha));
}

void PlainSquare::setOutlineSize(float size)
{
	this->m_outlineSize = size;
}

void PlainSquare::setOutlineRender(bool render)
{
	this->m_renderOutline = render;
	this->m_renderOutlineHover = render;
	this->m_renderOutlineClick = render;
}

void PlainSquare::setOutlineRender(bool renderOutline, bool renderHoverOutline, bool renderClickOutline)
{
	this->m_renderOutline = renderOutline;
	this->m_renderOutlineHover = renderHoverOutline;
	this->m_renderOutlineClick = renderClickOutline;
}

void PlainSquare::toggleOutline(bool render)
{
	this->m_renderOutline = render;
}
