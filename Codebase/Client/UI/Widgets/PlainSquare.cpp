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

	this->m_centerPosition = D2D1::Point2F(
		this->m_position.rect.left + (this->m_gridPosition.getCurrentPosition().m_width * 0.5f),
		this->m_position.rect.top + (this->m_gridPosition.getCurrentPosition().m_height * 0.5f)
	);
}

PlainSquare::PlainSquare(GridPosition position) noexcept
{
	this->m_clicked = false;
	this->m_hovering = false;
	this->m_renderOutline = true;
	this->m_renderFeedback = true;
	this->m_renderOutlineFeedback = true;
	this->m_skewAxisX = 0.0f;
	this->m_skewAxisY = 0.0f;
	this->m_roundness = 0.0f;
	this->m_outlineWidth = 2.5f;
	this->m_gridPosition = position;

	this->m_position = D2D1::RoundedRect(this->m_gridPosition.getPosition(), this->m_roundness * this->m_currentScale, this->m_roundness * this->m_currentScale);

	this->m_centerPosition = D2D1::Point2F(
		this->m_position.rect.left + (this->m_gridPosition.getCurrentPosition().m_width * 0.5f),
		this->m_position.rect.top + (this->m_gridPosition.getCurrentPosition().m_height * 0.5f)
	);

	this->m_color = WidgetColor(Color(0x905ea9, 1.0f), Color(0xffffff, 1.0f), Color(0xffffff, 1.0f));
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
	// Player clicked the square once and now released it,
	// Player has clicked it
	if ((IO::get()->mouseReleased(IO::MouseButton::LEFT) || GP::getInstance()->gamePadReleased(GP::A)) && checkMouseHover() && m_clicked)
	{
		m_clicked = false;
		return true;
	}
	// Player clicked the square put released it somewhere else,
	// Player did not push it
	else if ((IO::get()->mouseReleased(IO::MouseButton::LEFT) || GP::getInstance()->gamePadReleased(GP::A)) && !checkMouseHover())
	{
		m_clicked = false;
	}
	// Player is only holding down the square,
	// That does not mean they have clicked on it
	else if ((IO::get()->mousePressed(IO::MouseButton::LEFT) || GP::getInstance()->gamePadPressed(GP::A)) && checkMouseHover())
	{
		m_clicked = true;
	}

	return false;
}

void PlainSquare::changeGridposition(GridPosition position)
{
	this->m_gridPosition = position;
	this->update();
}

void PlainSquare::changePosition(float left, float right, float top, float bottom)
{
	this->m_gridPosition.changeCurrentPosition(left, right, top, bottom);
	this->update();
}

void PlainSquare::changeSkewAngle(float degreeInX, float degreeInY)
{
	this->m_skewAxisX = degreeInX;
	this->m_skewAxisY = degreeInY;
}

void PlainSquare::changeRoundness(float roundness)
{
	this->m_roundness = roundness;
	this->update();
}

void PlainSquare::changeColor(WidgetColor color)
{
	this->m_color = color;
}

void PlainSquare::changeColor(UINT32 hexColor)
{
	this->m_color.setBaseColor(Color(hexColor, this->m_color.getBaseColor().m_opacity));
}

void PlainSquare::changeOpacity(float alpha)
{
	this->m_color.setBaseColor(Color(this->m_color.getBaseColor().m_color, alpha));
}

void PlainSquare::toggleOutline(bool render)
{
	this->m_renderOutline = render;
}

void PlainSquare::render()
{
	// Set screw matrix
	Graphics::getInstance()->get2DRenderTarget()->SetTransform(
		D2D1::Matrix3x2F::Skew(
			this->m_skewAxisX,
			this->m_skewAxisY,
			this->m_centerPosition)
	);

	if (this->m_renderFeedback)
	{
		if (this->m_clicked)
		{
			this->updateBrush(m_color.getHoverColor().m_color, m_color.getHoverColor().m_opacity);
			Graphics::getInstance()->get2DRenderTarget()->FillRoundedRectangle(this->m_position, m_brush.Get());
		}
		else if (this->m_hovering)
		{
			this->updateBrush(m_color.getClickColor().m_color, m_color.getClickColor().m_opacity);
			Graphics::getInstance()->get2DRenderTarget()->FillRoundedRectangle(this->m_position, m_brush.Get());
		}
		else
		{
			this->updateBrush(m_color.getBaseColor().m_color, m_color.getBaseColor().m_opacity);
			Graphics::getInstance()->get2DRenderTarget()->FillRoundedRectangle(this->m_position, m_brush.Get());

			if(this->m_renderOutline)
			{
				this->updateBrush(m_color.getHoverColor().m_color, m_color.getHoverColor().m_opacity);
				Graphics::getInstance()->get2DRenderTarget()->DrawRoundedRectangle(this->m_position, m_brush.Get(), this->m_outlineWidth);
			}
		}
	}
	else if (this->m_renderOutlineFeedback)
	{
		this->updateBrush(m_color.getBaseColor().m_color, m_color.getBaseColor().m_opacity);
		Graphics::getInstance()->get2DRenderTarget()->FillRoundedRectangle(this->m_position, m_brush.Get());

		if (this->m_clicked)
		{
			this->updateBrush(m_color.getHoverColor().m_color, m_color.getHoverColor().m_opacity);
			Graphics::getInstance()->get2DRenderTarget()->DrawRoundedRectangle(this->m_position, m_brush.Get(), this->m_outlineWidth);
		}
		else if (this->m_hovering)
		{
			this->updateBrush(m_color.getClickColor().m_color, m_color.getClickColor().m_opacity);
			Graphics::getInstance()->get2DRenderTarget()->DrawRoundedRectangle(this->m_position, m_brush.Get(), this->m_outlineWidth);
		}
	}

	// reset screw matrix for other widgets
	Graphics::getInstance()->get2DRenderTarget()->SetTransform(
		D2D1::Matrix3x2F::Skew(
			0.0f,
			0.0f,
			this->m_centerPosition)
	);
}
