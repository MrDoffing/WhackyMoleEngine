#include "pch.h"
#include "Button.h"

// For checking if the mouse is within the button or not.
bool Button::checkMousePosition()
{
	return m_mouseX > m_buttonPosition.left 
		&& m_mouseX < m_buttonPosition.right
		&& m_mouseY > m_buttonPosition.top 
		&& m_mouseY < m_buttonPosition.bottom;
}

// The onEvent function will manage all possible interactions with the button.
// If the button gets interacted with it then sends out the event it has stored.
// This will be implimented later.
void Button::onEvent(const Event* e)
{
	EventID id = e->getID();
}

Button::Button() noexcept
{
	this->m_boxHoverColor = 0xffffff;
	this->m_boxHoverOpacity = 0.25f;
	this->m_buttonPosition = D2D1::RectF(100.0f, 600.0f, 300.0f, 700.0f);
	this->m_boxColor = 0xff9900;
	this->m_boxOpacity = 0.5f;
	this->m_textPadding = 10.0f;

	this->m_text.changeText(L"Text Holder");
	this->m_text.changePosition(D2D1::RectF(
		m_buttonPosition.left + m_textPadding,
		m_buttonPosition.top - m_textPadding,
		m_buttonPosition.right - m_textPadding,
		m_buttonPosition.bottom + m_textPadding
	)
	);
}

Button::Button(D2D1_RECT_F buttonPosition, std::wstring text, UINT32 hexColor, float opacity, float textPadding) noexcept
{
	this->m_boxHoverColor = 0xffffff;
	this->m_boxHoverOpacity = 0.5f;
	this->m_buttonPosition = buttonPosition;
	this->m_boxColor = hexColor;
	this->m_boxOpacity = opacity;
	this->m_textPadding = textPadding;

	this->m_text.changeText(text);
	this->m_text.changePosition(D2D1::RectF(
			buttonPosition.left + textPadding, 
			buttonPosition.top - textPadding, 
			buttonPosition.right - textPadding, 
			buttonPosition.bottom + textPadding
		)
	);
}

void Button::changeTextFormat(IDWriteTextFormat* format)
{
	this->m_text.changeFormat(format);
}

void Button::changeTextColor(UINT32 hexColor, float opacity)
{
	this->m_text.changeColor(hexColor, opacity);
}

void Button::ChangeText(std::wstring text)
{
	this->m_text.changeText(text);
}

D2D1_RECT_F Button::getInteractBox() const
{
	return m_buttonPosition;
}

// For now we currently do not have scalable UI,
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
	if (checkMousePosition()) 
	{
		this->updateBrush(m_boxHoverColor, m_boxHoverOpacity);
	}
	else 
	{
		this->updateBrush(m_boxColor, m_boxOpacity);
	}
	Graphics::getInstance()->get2DRenderTarget()->FillRectangle(m_buttonPosition, m_brush.Get());
	this->m_text.render();
}
