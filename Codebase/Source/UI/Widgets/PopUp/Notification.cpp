#include "pch.h"
#include "Notification.h"
#include "UITextFormats.h"



void Notification::scale()
{
	// Will scale later
}

void Notification::updatePosition()
{
	m_background->setGridPosition(m_gridPosition);

	if (m_icon != nullptr)
	{
		float2 iconPosition = float2(m_gridPosition.getAbsolutePosition().m_left + m_widthPadding + m_iconSize.x / 2.0f, (m_gridPosition.getAbsolutePosition().m_top + m_gridPosition.getAbsolutePosition().m_bottom) / 2.0f);
		m_icon->setGridPosition(
			GridPosition(
				iconPosition,
				m_iconSize
			)
		);
	}

	float2 titlePosition = float2(m_gridPosition.getAbsolutePosition().m_left + m_widthPadding * 2.0f + m_iconSize.x, m_gridPosition.getAbsolutePosition().m_top + m_heightPadding + m_titleSize.y / 2.0f);
	m_title->setGridPosition(
		GridPosition(
			titlePosition,
			m_titleSize,
			HorAlign::Left, VerAlign::Center
		)
	);

	float2 textPosition = float2(titlePosition.x, titlePosition.y + m_titleSize.y / 2.0f + m_titleTextPadding + m_textSize.y / 2.0f);
	m_text->setGridPosition(
		GridPosition(
			textPosition,
			m_textSize,
			HorAlign::Left, VerAlign::Center
		)
	);

}

void Notification::updateTimeVisiable(double dt)
{
	if (m_fade)
	{
		m_timeVisiable -= dt;
		if (m_timeVisiable < 0.0f)
		{
			//update fade
			m_opacity -= dt * 1.0f;
			setOpacity(m_opacity);
		}
	}
}

GridPosition Notification::calculateGridPosition(float2 position, std::wstring title, std::shared_ptr<TextFormat> titleFormat, std::wstring text, std::shared_ptr<TextFormat> textFormat)
{
	float2 titleSize = measureText(title, titleFormat->getFontName(), titleFormat->getFontSize(), m_maxTextWidth);
	if (titleSize.x > m_maxTextWidth)
	{
		titleSize.x = m_maxTextWidth;
	}

	float2 textSize = measureText(text, textFormat->getFontName(), textFormat->getFontSize(), m_maxTextWidth);
	if (textSize.x > m_maxTextWidth)
	{
		textSize.x = m_maxTextWidth;
	}

	float width = max(titleSize.x, textSize.x) + m_iconSize.x + m_widthPadding * 3.0f;
	float height = titleSize.y + textSize.y + m_heightPadding * 2.0f + m_titleTextPadding;

	GridPosition gridPosition = GridPosition(
		position.x,
		position.y,
		position.x + width,
		position.y + height
	);

	return gridPosition;
}



Notification::Notification(float2 position, std::wstring title, std::wstring text, std::wstring icon, float secondsVisiable) noexcept
{
	m_titleFormat = std::make_shared<TextFormat>(L"Luckiest Guy", 23.0f);
	m_textFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 20.0f);
	m_titleFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_textFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

	m_gridPosition = calculateGridPosition(position, title, m_titleFormat, text, m_textFormat);
	


	m_titleSize = measureText(title, m_titleFormat->getFontName(), m_titleFormat->getFontSize(), m_maxTextWidth) + float2(5.0f, 0.0f);
	if (m_titleSize.x > m_maxTextWidth)
	{
		m_titleSize.x = m_maxTextWidth;
	}

	float2 titlePosition = float2(m_gridPosition.getAbsolutePosition().m_left + m_widthPadding * 2.0f + m_iconSize.x, m_gridPosition.getAbsolutePosition().m_top + m_heightPadding + m_titleSize.y / 2.0f);
	m_title = std::make_shared<Text>(
		GridPosition(
			titlePosition,
			m_titleSize,
			HorAlign::Left, VerAlign::Center
		),
		m_titleFormat,
		title
	);
	m_title->setColor(UIPalette::CarrotOrange);


	
	m_textSize = measureText(text, m_textFormat->getFontName(), m_textFormat->getFontSize(), m_maxTextWidth) + float2(5.0f, 0.0f);
	if (m_textSize.x > m_maxTextWidth)
	{
		m_textSize.x = m_maxTextWidth;
	}

	float2 textPosition = float2(titlePosition.x, titlePosition.y + m_titleSize.y / 2.0f + m_titleTextPadding + m_textSize.y / 2.0f);
	m_text = std::make_shared<Text>(
		GridPosition(textPosition, m_textSize, HorAlign::Left, VerAlign::Center),
		m_textFormat,
		text
	);
	


	float2 iconPosition = float2(m_gridPosition.getAbsolutePosition().m_left + m_widthPadding + m_iconSize.x / 2.0f, (m_gridPosition.getAbsolutePosition().m_top + m_gridPosition.getAbsolutePosition().m_bottom) / 2.0f);
	m_icon = std::make_shared<SVGLoader>(
		GridPosition(iconPosition, m_iconSize), 
		icon
	);



	m_background = std::make_shared<UIRectangle>(m_gridPosition);
	m_background->setSolidFillColor(m_backgroundColor);
	m_background->setSolidOutline(m_outlineColor, 3.0f);
	m_background->setRoundness(5.0f);



	m_UIRoot = std::make_shared<UIGroup>();
	UINode::addChild(m_UIRoot);
	m_UIRoot->addChild(m_background);
	if (m_icon != nullptr)
		m_UIRoot->addChild(m_icon);
	m_UIRoot->addChild(m_title);
	m_UIRoot->addChild(m_text);

	setTimeVisiable(secondsVisiable);
}



void Notification::setPosition(float2 position)
{
	GridPosition oldGridPosition = m_gridPosition;
	m_gridPosition = GridPosition(
		position.x,
		position.y,
		position.x + oldGridPosition.getAbsolutePosition().m_width,
		position.y + oldGridPosition.getAbsolutePosition().m_height
	);
}

void Notification::setText(std::wstring text)
{
	m_text->setText(text);
}

void Notification::setTitle(std::wstring title)
{
	m_title->setText(title);
}

// Function used for fading in and out of the widget
// Currently the class does this, but it can also be done manually
void Notification::setOpacity(float alpha)
{
	m_backgroundColor.m_opacity = alpha - 0.2f;
	m_outlineColor.m_opacity = alpha - 0.2f;
	m_background->setSolidFillColor(m_backgroundColor);
	m_background->setSolidOutline(m_outlineColor, 3.0f);
	m_title->setOpacity(alpha);
	m_text->setOpacity(alpha);
	if (m_icon != nullptr)
		m_icon->setOpacity(alpha);
}

// Used if you want to reset the timer
void Notification::setTimeVisiable(float seconds)
{
	m_timeVisiable = seconds;
	m_opacity = 1.0f;
	setOpacity(m_opacity);
}

void Notification::setFade(bool willFade)
{
	m_fade = willFade;
	if (!m_fade)
	{
		m_opacity = 1.0f;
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
void Notification::update(double dt)
{
	updateTimeVisiable(dt);
	updatePosition();
}
