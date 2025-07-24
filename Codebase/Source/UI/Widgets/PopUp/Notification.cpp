#include "pch.h"
#include "Notification.h"

void Notification::scale()
{
	// Will scale later
}

void Notification::update()
{
	this->m_titleBackground = D2D1::RectF(
		this->m_gridPosition.getAbsolutePosition().m_left,
		this->m_gridPosition.getAbsolutePosition().m_top,
		this->m_gridPosition.getAbsolutePosition().m_right,
		this->m_gridPosition.getAbsolutePosition().m_top + this->m_titlebarHeight);

	this->m_background = D2D1::RectF(
		this->m_titleBackground.left,
		this->m_titleBackground.bottom,
		this->m_titleBackground.right,
		this->m_gridPosition.getAbsolutePosition().m_bottom);

	this->m_title.setAbsolutePosition(
		this->m_titleBackground.left + this->m_padding,
		this->m_titleBackground.right - this->m_padding,
		this->m_titleBackground.top,
		this->m_titleBackground.bottom);
	this->m_title.setColor(0xffffff, 1.0f);

	this->m_text.setAbsolutePosition(
		this->m_background.left + this->m_padding,
		this->m_background.right - this->m_padding,
		this->m_background.top + this->m_padding,
		this->m_background.bottom - this->m_padding);
}

void Notification::draw(const D2D1::Matrix3x2F& transform)
{
	this->setBrush(this->m_backgroundColor.m_color, this->m_backgroundColor.m_opacity);
	Graphics2D::FillRectangle(this->m_background, this->m_brush.Get());

	this->setBrush(this->m_titleBackgroundColor.m_color, this->m_titleBackgroundColor.m_opacity);
	Graphics2D::FillRectangle(this->m_titleBackground, this->m_brush.Get());

	this->m_title.render(transform);
	this->m_text.render(transform);
}

Notification::Notification(GridPosition position, std::wstring title, std::wstring text, float secondsVisiable) noexcept
{
	std::shared_ptr<TextFormat> titleFormat = std::make_shared<TextFormat>(L"Luckiest Guy", 23.0f);
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(L"Blogger Sans", 20.0f);
	titleFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	textFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

	this->m_timeVisiable = secondsVisiable;

	this->m_gridPosition = position;
	this->m_titleBackground = D2D1::RectF(
		this->m_gridPosition.getAbsolutePosition().m_left,
		this->m_gridPosition.getAbsolutePosition().m_top,
		this->m_gridPosition.getAbsolutePosition().m_right,
		this->m_gridPosition.getAbsolutePosition().m_top + this->m_titlebarHeight);

	this->m_background = D2D1::RectF(
		this->m_titleBackground.left,
		this->m_titleBackground.bottom,
		this->m_titleBackground.right,
		this->m_gridPosition.getAbsolutePosition().m_bottom);
	
	this->m_title.setText(title);
	this->m_title.setFormat(titleFormat);
	this->m_title.setAbsolutePosition(
		this->m_titleBackground.left + this->m_padding,
		this->m_titleBackground.right - this->m_padding,
		this->m_titleBackground.top,
		this->m_titleBackground.bottom);
	this->m_title.setColor(0xffffff, 1.0f);

	this->m_text.setText(text);
	this->m_text.setFormat(textFormat);
	this->m_text.setAbsolutePosition(
		this->m_background.left + this->m_padding,
		this->m_background.right - this->m_padding,
		this->m_background.top + this->m_padding,
		this->m_background.bottom - this->m_padding);
	this->m_text.setColor(0xffffff, 1.0f);

	this->m_backgroundColor = Color(0x2e222f, 0.8f);
	this->m_titleBackgroundColor = Color(0xfb6b1d, 1.0f);
}

void Notification::setTitleFormat(std::shared_ptr<TextFormat> textFormat)
{
	this->m_title.setFormat(textFormat);
}

void Notification::setTextFormat(std::shared_ptr<TextFormat> textFormat)
{
	this->m_text.setFormat(textFormat);
}

void Notification::setText(std::wstring text)
{
	this->m_text.setText(text);
}

void Notification::setTitle(std::wstring title)
{
	this->m_title.setText(title);
}

// Function used for fading in and out of the widget
// Currently the class does this, but it can also be done manually
void Notification::setOpacity(float alpha)
{
	this->m_backgroundColor.m_opacity = alpha - 0.2f;
	this->m_titleBackgroundColor.m_opacity = alpha;
	this->m_title.setOpacity(alpha);
	this->m_text.setOpacity(alpha);
}

// Used if you want to reset the timer
void Notification::setTimeVisiable(float seconds)
{
	this->m_timeVisiable = seconds;
	this->m_opacity = 1.0f;
	this->setOpacity(this->m_opacity);
}

void Notification::setFade(bool willFade)
{
	this->m_fade = willFade;
	if (!this->m_fade)
	{
		this->m_opacity = 1.0f;
	}
}

float Notification::getOpacity() const
{
	return m_opacity;
}

bool Notification::isFinished() const
{
	return m_timeVisiable <= 0.0f && m_opacity <= 0.0f;
}

// Need to be put in update to work
void Notification::updateTimeVisiable(float dt)
{
	if (this->m_fade) 
	{
		this->m_timeVisiable -= dt;
		if (this->m_timeVisiable < 0.0f)
		{
			//update fade
			this->m_opacity -= dt * 5.0f;
			this->setOpacity(this->m_opacity);
		}
	}
}
