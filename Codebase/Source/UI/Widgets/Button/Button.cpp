#include "pch.h"
#include "Button.h"
#include "GamePadHandler.h"
#include "Controls.h"
#include "Localization.h"

std::unique_ptr<Sound> Button::m_hover;
std::unique_ptr<Sound> Button::m_click;

Button::Button(UIPosition position, std::shared_ptr<TextFormat> format, std::wstring text, float textPadding, float roundness) noexcept
{
	this->m_clicked = false;
	this->m_scalable = true;
	this->m_renderRounded = true;
	this->m_renderDropShadow = true;
	this->m_hovering = false;
	this->m_gamepadDown = false;
	this->m_gamepadHover = false;

	if (m_hover.get() == nullptr) {
		m_hover = std::make_unique<Sound>();
		m_hover->setSound("button_hover");
		m_hover->setEffects(false);
	}

	if (m_click.get() == nullptr) {
		m_click = std::make_unique<Sound>();
		m_click->setSound("button_click");
		m_click->setEffects(false);
	}

	this->m_roundness = roundness;
	this->m_UIPosition = position;
	this->m_position = D2D1::RoundedRect(this->m_UIPosition.getRect(), this->m_roundness * this->m_globalScale, this->m_roundness * this->m_globalScale);
	this->m_hitbox = this->m_position.rect;
	this->m_buttonOutlineThickness = 1.f;

	this->m_textPadding = textPadding;
	this->m_currentTextPadding = textPadding;

	this->m_text = Text(UIPosition(
		m_position.rect.left + m_textPadding,
		m_position.rect.top + m_textPadding,
		m_position.rect.right - m_textPadding,
		m_position.rect.bottom - m_textPadding),
		format,
		text
	);

	this->m_dropShadow = 2.0f;
	this->m_textShadow = Text(UIPosition(
		this->m_text.getUIPosition().getLeftEdge() + this->m_dropShadow,
		this->m_text.getUIPosition().getTopEdge() + this->m_dropShadow,
		this->m_text.getUIPosition().getRightEdge() + this->m_dropShadow,
		this->m_text.getUIPosition().getBottomEdge() + this->m_dropShadow),
		format,
		text
	);

	this->m_buttonColor = WidgetColor(Color(0x6b3e75, 0.0f), Color(0x6b3e75, 1.0f), Color(0x45293f, 1.0f));
	this->m_buttonOutlineColor = WidgetColor(Color(0x6b3e75, 0.0f), Color(0x6b3e75, 0.0f), Color(0x45293f, 0.0f));
	this->m_textColor = WidgetColor(Color(0xffffff, 1.0f), Color(0xf79617, 1.0f), Color(0xf79617, 1.0f));
	this->m_textShadowColor = WidgetColor(Color(0xf79617, 1.0f), Color(0xffffff, 1.0f), Color(0xffffff, 1.0f));
}

bool Button::checkMouseHover()
{
	if (!isVisible())
		return false;
	D2D1_RECT_F rect = m_UIPosition.getRect();
	float2 relativeMP = UIComponent::getRelativeMousePosition();
	return relativeMP.x > rect.left
		&& relativeMP.x < rect.right
		&& relativeMP.y > rect.top
		&& relativeMP.y < rect.bottom
		&& IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE;
}

bool Button::checkMouseClick()
{
	bool isHovering = checkMouseHover() && !Controls::usingGamePad();
	if (!m_hovering && isHovering)
	{
		if (this->m_hover->isPlaying())
			this->m_hover->stop();

		this->m_hover->play();
	}
	m_hovering = isHovering;

	// Player clicked the button once and now released it,
	// Player has clicked the button
	if ((IO::get()->mouseReleased(IO::MouseButton::LEFT) /*|| GP::getInstance()->gamePadReleased(GamePadButton::A)*/) && isHovering && m_clicked)
	{
		this->m_click->play();
		this->m_clicked = false;
		return true;
	}
	// Player clicked the button put released it somewhere else,
	// Player did not push the button
	else if ((IO::get()->mouseReleased(IO::MouseButton::LEFT) /*|| GP::getInstance()->gamePadReleased(GamePadButton::A)*/) && !isHovering)
	{
		m_clicked = false;
	}
	// Player is only holding down the button,
	// That does not mean they have clicked on it
	else if ((IO::get()->mousePressed(IO::MouseButton::LEFT) /*|| GP::getInstance()->gamePadPressed(GamePadButton::A)*/) && isHovering)
	{
		m_clicked = true;
	}

	return false;
}

void Button::setButtonColor(Color baseColor, Color hoverColor, Color clickColor)
{
	this->m_buttonColor.setBaseColor(baseColor);
	this->m_buttonColor.setHoverColor(hoverColor);
	this->m_buttonColor.setClickColor(clickColor);
}

void Button::setButtonOutlineColor(Color baseColor, Color hoverColor, Color clickColor)
{
	this->m_buttonOutlineColor.setBaseColor(baseColor);
	this->m_buttonOutlineColor.setHoverColor(hoverColor);
	this->m_buttonOutlineColor.setClickColor(clickColor);
}

void Button::setTextColor(Color baseColor, Color hoverColor, Color clickColor)
{
	this->m_textColor.setBaseColor(baseColor);
	this->m_textColor.setHoverColor(hoverColor);
	this->m_textColor.setClickColor(clickColor);
}

void Button::setTextShadowColor(Color baseColor, Color hoverColor, Color clickColor)
{
	this->m_textShadowColor.setBaseColor(baseColor);
	this->m_textShadowColor.setHoverColor(hoverColor);
	this->m_textShadowColor.setClickColor(clickColor);
}

void Button::setAbsolutePosition(float left, float right, float top, float bottom)
{
	this->m_UIPosition = UIPosition(left, right, top, bottom);
	this->m_position = D2D1::RoundedRect(this->m_UIPosition.getRect(), this->m_roundness * this->m_globalScale, this->m_roundness * this->m_globalScale);

	this->m_text.setUIPosition(UIPosition(
		m_position.rect.left + m_textPadding,
		m_position.rect.top + m_textPadding,
		m_position.rect.right - m_textPadding,
		m_position.rect.bottom - m_textPadding
	));

	this->m_textShadow.setUIPosition(UIPosition(
		this->m_text.getUIPosition().getLeftEdge() + this->m_dropShadow,
		this->m_text.getUIPosition().getTopEdge() + this->m_dropShadow,
		this->m_text.getUIPosition().getRightEdge() + this->m_dropShadow,
		this->m_text.getUIPosition().getBottomEdge() + this->m_dropShadow
	));

	this->createHitBox();

	/*
	this->m_text.setUIPosition(UIPosition(
		left + this->m_currentTextPadding,
		right - this->m_currentTextPadding,
		top + this->m_currentTextPadding,
		bottom - this->m_currentTextPadding
	));

	this->m_textShadow.setUIPosition(UIPosition(
		this->m_text.getUIPosition().getLeftEdge() + this->m_dropShadow,
		this->m_text.getUIPosition().getRightEdge() + this->m_dropShadow,
		this->m_text.getUIPosition().getTopEdge() + this->m_dropShadow,
		this->m_text.getUIPosition().getBottomEdge() + this->m_dropShadow
	));
	*/
}

void Button::setTextFormat(std::shared_ptr<TextFormat> format)
{
	this->m_text.setFormat(format);
	this->m_textShadow.setFormat(format);
}

void Button::setText(std::wstring text)
{
	std::wstring buttonText = Localization::toButtonCase(text);
	this->m_text.setText(buttonText);
	this->m_textShadow.setText(buttonText);
}

void Button::setScalable(bool scalable)
{
	this->m_scalable = scalable;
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
	return m_text.getText();
}

void Button::setButtonOutlineThickness(float thickness)
{
	this->m_buttonOutlineThickness = thickness;
}

void Button::setGamepadDown(bool gpDown)
{
	m_gamepadDown = gpDown;
	if (gpDown)
	{
		if (this->m_hover->isPlaying())
		{
			this->m_hover->stop();
		}

		this->m_hover->play();
	}
}

void Button::setHover(bool gpHover)
{
	m_gamepadHover = gpHover;
	if (gpHover)
	{
		if (this->m_hover->isPlaying())
		{
			this->m_hover->stop();
		}

		this->m_hover->play();
	}
}

// For now we currently do not have readjustable UI,
// This will be fixed at a later stage and will happen in this function.
void Button::refreshUI()
{
	float scale = getGlobalScale();
	float2 position = m_UIPosition.getPosition();

	m_position = D2D1::RoundedRect(m_UIPosition.getRect(), m_roundness * scale, m_roundness * scale);
	//m_background->setUIPosition(UIPosition(position, m_notificationSize * scale, HorAlign::Left, VerAlign::Top));

	this->m_text.setUIPosition(UIPosition(
		m_position.rect.left + m_textPadding,
		m_position.rect.top + m_textPadding,
		m_position.rect.right - m_textPadding,
		m_position.rect.bottom - m_textPadding
	));

	this->m_textShadow.setUIPosition(UIPosition(
		this->m_text.getUIPosition().getLeftEdge() + this->m_dropShadow,
		this->m_text.getUIPosition().getTopEdge() + this->m_dropShadow,
		this->m_text.getUIPosition().getRightEdge() + this->m_dropShadow,
		this->m_text.getUIPosition().getBottomEdge() + this->m_dropShadow
	));

	/*
	m_text.setUIPosition(UIPosition(
		m_position.rect.left + m_currentTextPadding,
		m_position.rect.right - m_currentTextPadding,
		m_position.rect.top + m_currentTextPadding,
		m_position.rect.bottom - m_currentTextPadding
	));

	m_text.setUIPosition(m_UIPosition);

	m_textShadow.setUIPosition(UIPosition(
		m_position.rect.left + m_currentTextPadding + this->m_dropShadow,
		m_position.rect.right - m_currentTextPadding + this->m_dropShadow,
		m_position.rect.top + m_currentTextPadding + this->m_dropShadow,
		m_position.rect.bottom - m_currentTextPadding + this->m_dropShadow
	));
	*/
}

// Here is where we render the button. 
// It is done by first setting the color and rendering the button block,
// Then we do the same for the text and render it on top of the block and voila! we have a button.
// Depending on mouse position we render the button differently.
void Button::draw(const D2D1::Matrix3x2F& transform)
{
	Color buttonColor[(size_t)ButtonState::LENGTH] = {
		m_buttonColor.getBaseColor(),
		m_buttonColor.getHoverColor(),
		m_buttonColor.getClickColor()
	};
	Color buttonOutlineColor[(size_t)ButtonState::LENGTH] = {
		m_buttonOutlineColor.getBaseColor(),
		m_buttonOutlineColor.getHoverColor(),
		m_buttonOutlineColor.getClickColor()
	};
	Color textColor[(size_t)ButtonState::LENGTH] = {
		m_textColor.getBaseColor(),
		m_textColor.getHoverColor(),
		m_textColor.getClickColor()
	};
	Color textShadowColor[(size_t)ButtonState::LENGTH] = {
		m_textShadowColor.getBaseColor(),
		m_textShadowColor.getHoverColor(),
		m_textShadowColor.getClickColor()
	};
	ButtonState buttonState = (m_clicked ? ButtonState::Clicked : (m_hovering ? ButtonState::Hovered : (m_gamepadDown ? ButtonState::Clicked : (m_gamepadHover ? ButtonState::Hovered : ButtonState::Default))));

	// Render based on the set colors
	if (m_renderRounded)
	{
		this->setBrush(buttonColor[(size_t)buttonState].m_color, buttonColor[(size_t)buttonState].m_opacity);
		Graphics2D::FillRoundedRectangle(this->m_position, m_brush.Get());
		this->setBrush(buttonOutlineColor[(size_t)buttonState].m_color, buttonOutlineColor[(size_t)buttonState].m_opacity);
		Graphics2D::DrawRoundedRectangle(this->m_position, m_brush.Get(), m_buttonOutlineThickness);
	}
	else
	{
		this->setBrush(buttonColor[(size_t)buttonState].m_color, buttonColor[(size_t)buttonState].m_opacity);
		Graphics2D::FillRectangle(this->m_position.rect, m_brush.Get());
		this->setBrush(buttonOutlineColor[(size_t)buttonState].m_color, buttonOutlineColor[(size_t)buttonState].m_opacity);
		Graphics2D::DrawRectangle(this->m_position.rect, m_brush.Get(), m_buttonOutlineThickness);
	}

	if (m_renderDropShadow)
	{
		this->m_textShadow.setColor(textShadowColor[(size_t)buttonState].m_color, textShadowColor[(size_t)buttonState].m_opacity);
		this->m_textShadow.render(transform);
	}
	this->m_text.setColor(textColor[(size_t)buttonState].m_color, textColor[(size_t)buttonState].m_opacity);
	this->m_text.render(transform);
}
