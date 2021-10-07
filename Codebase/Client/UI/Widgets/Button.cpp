#include "pch.h"
#include "Button.h"

Button::Button(GridPosition position, IDWriteTextFormat* format, std::wstring text, float textPadding, float roundness) noexcept
{
	this->m_clicked = false;
	this->m_renderRounded = true;
	this->m_renderDropShadow = true;
	this->m_gridPosition = position;
	this->m_position = D2D1::RoundedRect(this->m_gridPosition.getPosition(), 5.0f, 5.0f);
	this->m_textPadding = textPadding;

	this->m_text = std::unique_ptr<Text>(new Text(GridPosition(
		m_position.rect.left + m_textPadding,
		m_position.rect.right - m_textPadding,
		m_position.rect.top + m_textPadding,
		m_position.rect.bottom - m_textPadding),
		format,
		text)
	);

	this->m_dropShadow = 2.0f;
	this->m_textShadow = std::unique_ptr<Text>(new Text(GridPosition(
		this->m_text->getPosition().left + this->m_dropShadow,
		this->m_text->getPosition().right + this->m_dropShadow,
		this->m_text->getPosition().top + this->m_dropShadow,
		this->m_text->getPosition().bottom + this->m_dropShadow),
		format,
		text)
		);

	this->m_buttonColor = std::unique_ptr<WidgetColor>(new WidgetColor(Color(0x0b8a8f, 1.0f), Color(0x0b8a8f, 1.0f), Color(0x0b5e65, 1.0f)));
	this->m_textColor = std::unique_ptr<WidgetColor>(new WidgetColor(Color(0xffffff, 1.0f), Color(0xf79617, 1.0f), Color(0xf79617, 1.0f)));
	this->m_textShadowColor = std::unique_ptr<WidgetColor>(new WidgetColor(Color(0xf79617, 1.0f), Color(0xffffff, 1.0f), Color(0xffffff, 1.0f)));
}

bool Button::checkMouseHover()
{
	return IO::get()->getMouseCoordinates().x > m_position.rect.left
		&& IO::get()->getMouseCoordinates().x < m_position.rect.right
		&& IO::get()->getMouseCoordinates().y > m_position.rect.top
		&& IO::get()->getMouseCoordinates().y < m_position.rect.bottom
		&& IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE;
}

bool Button::checkMouseClick()
{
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

void Button::changeButtonColor(Color baseColor, Color hoverColor, Color clickColor)
{
	this->m_buttonColor->setBaseColor(baseColor);
	this->m_buttonColor->setHoverColor(hoverColor);
	this->m_buttonColor->setClickColor(clickColor);
}

void Button::changeTextColor(Color baseColor, Color hoverColor, Color clickColor)
{
	this->m_textColor->setBaseColor(baseColor);
	this->m_textColor->setHoverColor(hoverColor);
	this->m_textColor->setClickColor(clickColor);
}

void Button::changeTextShadowColor(Color baseColor, Color hoverColor, Color clickColor)
{
	this->m_textShadowColor->setBaseColor(baseColor);
	this->m_textShadowColor->setHoverColor(hoverColor);
	this->m_textShadowColor->setClickColor(clickColor);
}

void Button::changeButtonPosition(D2D1_RECT_F buttonPosition, float roundness)
{
	this->m_position = D2D1::RoundedRect(buttonPosition, roundness, roundness);
	this->changeTextPosition(D2D1::RectF(
		m_position.rect.left + this->m_textPadding,
		m_position.rect.top + this->m_textPadding,
		m_position.rect.right - this->m_textPadding,
		m_position.rect.bottom - this->m_textPadding));
}

void Button::changeButtonPosition(GridPosition buttonPosition, float roundness)
{
	this->m_gridPosition = buttonPosition;
	this->m_position = D2D1::RoundedRect(this->m_gridPosition.getPosition(), roundness, roundness);
	this->changeTextPosition(GridPosition(
		m_position.rect.left + this->m_textPadding,
		m_position.rect.top + this->m_textPadding,
		m_position.rect.right - this->m_textPadding,
		m_position.rect.bottom - this->m_textPadding));
}

void Button::changeTextPosition(D2D1_RECT_F TextPosition)
{
	this->m_text->changePosition(TextPosition);

	this->m_textShadow->changePosition(
		D2D1::RectF(
		this->m_text->getPosition().left + this->m_dropShadow,
		this->m_text->getPosition().top + this->m_dropShadow,
		this->m_text->getPosition().right + this->m_dropShadow,
		this->m_text->getPosition().bottom + this->m_dropShadow)
	);
}

void Button::changeTextPosition(GridPosition TextPosition)
{
	this->m_text->changePosition(TextPosition);

	this->m_textShadow->changePosition(GridPosition(
			this->m_text->getPosition().left + this->m_dropShadow,
			this->m_text->getPosition().right + this->m_dropShadow,
			this->m_text->getPosition().top + this->m_dropShadow,
			this->m_text->getPosition().bottom + this->m_dropShadow)
	);
}

void Button::changeTextFormat(IDWriteTextFormat* format)
{
	this->m_text->changeFormat(format);
}

void Button::changeText(std::wstring text)
{
	this->m_text->changeText(text);
}

void Button::displayTextDropShadow(bool display)
{
	this->m_renderDropShadow = display;
}

void Button::displayRoundedButtonCorners(bool display)
{
	this->m_renderRounded = display;
}

std::wstring Button::getText() const
{
	return m_text.get()->getText();
}

D2D1_RECT_F Button::getPosition() const
{
	return m_position.rect;
}

void Button::scale()
{
	//this->m_gridPosition.updateSize(
	//	this->m_gridPosition.getOriginalSize().m_left * this->m_currentScale,
	//	this->m_gridPosition.getOriginalSize().m_right * this->m_currentScale,
	//	this->m_gridPosition.getOriginalSize().m_top * this->m_currentScale,
	//	this->m_gridPosition.getOriginalSize().m_bottom * this->m_currentScale
	//);
	//this->update();
}

// For now we currently do not have readjustable UI,
// This will be fixed at a later stage and will happen in this function.
void Button::update()
{
	this->m_position = D2D1::RoundedRect(this->m_gridPosition.getPosition(), 5.0f, 5.0f);
	this->m_text->changePosition(GridPosition(
		m_position.rect.left + m_textPadding,
		m_position.rect.right - m_textPadding,
		m_position.rect.top + m_textPadding,
		m_position.rect.bottom - m_textPadding)
	);
	this->m_textShadow->changePosition(GridPosition(
		this->m_text->getPosition().left + this->m_dropShadow,
		this->m_text->getPosition().right + this->m_dropShadow,
		this->m_text->getPosition().top + this->m_dropShadow,
		this->m_text->getPosition().bottom + this->m_dropShadow)
	);
}

// Here is where we render the button. 
// It is done by first setting the color and rendering the button block,
// Then we do the same for the text and render it on top of the block and voila! we have a button.
// Depending on mouse position we render the button differently.
void Button::render()
{
	// If clicked
	if (this->m_clicked)
	{
		this->updateBrush(m_buttonColor->getClickColor().m_color, m_buttonColor->getClickColor().m_opacity);
		this->m_text->changeColor(m_textColor->getClickColor().m_color, m_textColor->getClickColor().m_opacity);
		this->m_textShadow->changeColor(m_textShadowColor->getClickColor().m_color, m_textShadowColor->getClickColor().m_opacity);
	}
	// If hover
	else if (checkMouseHover()) 
	{
		this->updateBrush(m_buttonColor->getHoverColor().m_color, m_buttonColor->getHoverColor().m_opacity);
		this->m_text->changeColor(m_textColor->getHoverColor().m_color, m_textColor->getHoverColor().m_opacity);
		this->m_textShadow->changeColor(m_textShadowColor->getHoverColor().m_color, m_textShadowColor->getHoverColor().m_opacity);
	}
	// Otherwise base color
	else 
	{
		this->updateBrush(m_buttonColor->getBaseColor().m_color, m_buttonColor->getBaseColor().m_opacity);
		this->m_text->changeColor(m_textColor->getBaseColor().m_color, m_textColor->getBaseColor().m_opacity);
		this->m_textShadow->changeColor(m_textShadowColor->getBaseColor().m_color, m_textShadowColor->getBaseColor().m_opacity);
	}
	// Render based on the set colors

	if (m_renderRounded)
	{
		Graphics::getInstance()->get2DRenderTarget()->FillRoundedRectangle(this->m_position, m_brush.Get());
	}
	else
	{
		Graphics::getInstance()->get2DRenderTarget()->FillRectangle(this->m_position.rect, m_brush.Get());
	}

	if (m_renderDropShadow)
	{
		this->m_textShadow->render();
	}
	this->m_text->render();
}
