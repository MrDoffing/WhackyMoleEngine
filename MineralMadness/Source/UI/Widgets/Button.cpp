#include "pch.h"
#include "Button.h"

Button::Button() noexcept
{
	this->m_position = D2D1::RectF(100.0f, 600.0f, 300.0f, 700.0f);
	this->m_text.changeText(L"Text Holder");
	this->m_textPadding = 10.0f;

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

	this->m_text.changePosition(D2D1::RectF(
		m_position.left + m_textPadding,
		m_position.top + m_textPadding,
		m_position.right - m_textPadding,
		m_position.bottom - m_textPadding
	)
	);
}

Button::Button(D2D1_RECT_F buttonPosition, IDWriteTextFormat* format, std::wstring text, float textPadding) noexcept
{
	this->m_position = buttonPosition;
	this->m_text.changeFormat(format);
	this->m_text.changeText(text);
	this->m_textPadding = textPadding;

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

	this->m_text.changePosition(D2D1::RectF(
		m_position.left + m_textPadding,
		m_position.top + m_textPadding,
		m_position.right - m_textPadding,
		m_position.bottom - m_textPadding
	)
	);
}

bool Button::checkMouseHover()
{
	return IO::get()->getMouseCoordinates().x > m_position.left
		&& IO::get()->getMouseCoordinates().x < m_position.right
		&& IO::get()->getMouseCoordinates().y > m_position.top
		&& IO::get()->getMouseCoordinates().y < m_position.bottom;
}

bool Button::checkMouseClick()
{
	return IO::get()->mousePressed(IO::MouseButton::LEFT) && checkMouseHover();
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
	this->m_text.changeFormat(format);
}

void Button::ChangeText(std::wstring text)
{
	this->m_text.changeText(text);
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
// If the player is hovering the button we also draw and dispatch hovering feedback.
void Button::render()
{
	// If clicked
	if (checkMouseClick()) {
		this->updateBrush(m_buttonClickColor, m_buttonClickOpacity);
		this->m_text.changeColor(m_textClickColor, m_textClickOpacity);
	}
	// If hover
	else if (checkMouseHover()) {
		this->updateBrush(m_buttonHoverColor, m_buttonHoverOpacity);
		this->m_text.changeColor(m_textHoverColor, m_textHoverOpacity);
	}
	// Otherwise base color
	else {
		this->updateBrush(m_buttonBaseColor, m_buttonBaseOpacity);
		this->m_text.changeColor(m_textBaseColor, m_textBaseOpacity);
	}
	// Render based on the set colors
	Graphics::getInstance()->get2DRenderTarget()->FillRectangle(m_position, m_brush.Get());
	this->m_text.render();
}
