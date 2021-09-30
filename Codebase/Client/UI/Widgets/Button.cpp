#include "pch.h"
#include "Button.h"

Button::Button(D2D1_RECT_F buttonPosition, IDWriteTextFormat* format, std::wstring text, float textPadding) noexcept
{
	this->m_clicked = false;
	this->m_position = buttonPosition;
	this->m_textPadding = textPadding;

	this->m_text = std::unique_ptr<Text>(new Text(D2D1::RectF(
		m_position.left + m_textPadding,
		m_position.top + m_textPadding,
		m_position.right - m_textPadding,
		m_position.bottom - m_textPadding), 
		format,
		text)
	);

	this->m_buttonBaseColor = 0xcc0000;
	this->m_buttonBaseOpacity = 1.0f;
	this->m_textBaseColor = 0xffffff;
	this->m_textBaseOpacity = 1.0f;

	this->m_buttonHoverColor = 0xcc0000;
	this->m_buttonHoverOpacity = 0.5f;
	this->m_textHoverColor = 0xffffff;
	this->m_textHoverOpacity = 1.0f;

	this->m_buttonClickColor = 0x3366ff;
	this->m_buttonClickOpacity = 1.0f;
	this->m_textClickColor = 0xffffff;
	this->m_textClickOpacity = 1.0f;
}

bool Button::checkMouseHover()
{
	return IO::get()->getMouseCoordinates().x > m_position.left
		&& IO::get()->getMouseCoordinates().x < m_position.right
		&& IO::get()->getMouseCoordinates().y > m_position.top
		&& IO::get()->getMouseCoordinates().y < m_position.bottom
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

void Button::changeBaseColor(UINT32 ButtonHexColor, float ButtonOpacity, UINT32 TextHexColor, float TextOpacity)
{
	this->m_buttonBaseColor = ButtonHexColor;
	this->m_buttonBaseOpacity = ButtonOpacity;
	this->m_textBaseColor = TextHexColor;
	this->m_textBaseOpacity = TextOpacity;
}

void Button::changeHoverColor(UINT32 ButtonHexColor, float ButtonOpacity, UINT32 TextHexColor, float TextOpacity)
{
	this->m_buttonHoverColor = ButtonHexColor;
	this->m_buttonHoverOpacity = ButtonOpacity;
	this->m_textHoverColor = TextHexColor;
	this->m_textHoverOpacity = TextOpacity;
}

void Button::changeClickColor(UINT32 ButtonHexColor, float ButtonOpacity, UINT32 TextHexColor, float TextOpacity)
{
	this->m_buttonClickColor = ButtonHexColor;
	this->m_buttonClickOpacity = ButtonOpacity;
	this->m_textClickColor = TextHexColor;
	this->m_textClickOpacity = TextOpacity;
}

void Button::changeTextFormat(IDWriteTextFormat* format)
{
	this->m_text->changeFormat(format);
}

void Button::ChangeText(std::wstring text)
{
	this->m_text->changeText(text);
}

std::wstring Button::getText() const
{
	return m_text.get()->getText();
}

D2D1_RECT_F Button::getPosition() const
{
	return m_position;
}

// For now we currently do not have readjustable UI,
// This will be fixed at a later stage and will happen in this function.
void Button::update()
{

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
		this->updateBrush(m_buttonClickColor, m_buttonClickOpacity);
		this->m_text->changeColor(m_textClickColor, m_textClickOpacity);
	}
	// If hover
	else if (checkMouseHover()) 
	{
		this->updateBrush(m_buttonHoverColor, m_buttonHoverOpacity);
		this->m_text->changeColor(m_textHoverColor, m_textHoverOpacity);
	}
	// Otherwise base color
	else 
	{
		this->updateBrush(m_buttonBaseColor, m_buttonBaseOpacity);
		this->m_text->changeColor(m_textBaseColor, m_textBaseOpacity);
	}
	// Render based on the set colors
	Graphics::getInstance()->get2DRenderTarget()->FillRectangle(m_position, m_brush.Get());
	this->m_text->render();
}
