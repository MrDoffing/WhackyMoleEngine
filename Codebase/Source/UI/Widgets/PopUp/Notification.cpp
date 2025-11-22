#include "pch.h"
#include "Notification.h"
#include "UITextFormats.h"
#include "UIPosition.h"


void Notification::refreshUI()
{
	float scale = getGlobalScale();
	float2 position = m_UIPosition.getPosition();
	//The backgrounds
	m_background->setUIPosition(UIPosition(position, m_notificationSize * scale, HorAlign::Left, VerAlign::Top));
	m_colorStrip->setUIPosition(UIPosition(position, m_titleBackgroundSize * scale, HorAlign::Left, VerAlign::Top));

	//The icon
	if (m_icon != nullptr)
	{
		float2 iconPosition = position + (float2(m_iconGeneric.x * 0.5f, m_titleBackgroundSize.y + (m_iconGeneric.y * 0.5f)) * scale);
		//The triangle and circle have different sizes
		if (m_notificationType = NotificationType::Warning) {
			m_icon->setUIPosition(UIPosition(iconPosition, m_iconTriangleSize * scale, HorAlign::Center, VerAlign::Center));
			m_padding = (m_notificationSize.y - m_titleBackgroundSize.y - m_iconTriangleSize.y) * 0.5f;
			m_icon->refreshUI();
		}
		else {
			m_icon->setUIPosition(UIPosition(iconPosition, m_iconCircleSize * scale, HorAlign::Center, VerAlign::Center));
			m_padding = (m_notificationSize.y - m_titleBackgroundSize.y - m_iconCircleSize.y) * 0.5f;
			m_icon->refreshUI();
		}
	}

	//The text;
	float2 titlePosition = position + (float2(m_iconGeneric.x, 0.0f) * scale);
	float2 titleSize = (m_titleBackgroundSize) - float2(m_iconGeneric.x, 0.0f);
	m_title->setUIPosition(UIPosition(titlePosition, titleSize * scale, HorAlign::Left, VerAlign::Top));
	m_title->setFontSize(m_fontSize * scale);
	m_title->refreshUI();

	float2 textPosition = position + (float2(m_iconGeneric.x, m_titleBackgroundSize.y + m_padding) * scale);
	float2 textSize = (m_notificationSize) - float2(m_iconGeneric.x + m_padding, m_titleBackgroundSize.y + m_padding + m_padding);
	m_text->setUIPosition(UIPosition(textPosition, textSize * scale, HorAlign::Left, VerAlign::Top));
	m_text->setFontSize(m_fontSize * scale);
	m_text->refreshUI();
}

void Notification::updateTimeVisiable(float dt)
{
	if (m_fade)
	{
		m_timeVisiable -= (float)dt;
		if (m_timeVisiable < 0.0f)
		{
			//update fade
			m_opacity -= (float)dt * 1.0f;
			setOpacity(m_opacity);
		}
	}
}

float2 Notification::calculateNotificationSize(std::wstring text, std::shared_ptr<TextFormat> format)
{
	float scale = getGlobalScale();
	float2 size = measureText(text, format->getFontName(), format->getFontSize(), m_maxWidth * scale);
	if (size.x > m_maxWidth)
	{
		size.x = m_maxWidth;
	}
	return size;
}

Notification::Notification(float2 position, std::wstring title, std::wstring text, std::wstring icon, float secondsVisiable) noexcept
{
	//Steph has a 2K screen so it's just easier for me to make things after my screen first and then change
	m_localScale = 0.5f;
	float scale = getGlobalScale();
	std::shared_ptr<TextFormat> titleFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), m_fontSize);
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), m_fontSize);
	titleFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	titleFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	textFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

	if (icon == L"Info_icon.svg") {
		m_notificationType = NotificationType::Information;
		m_colorStripColor = UIPalette::Notification::Infomation;
	}
	else if (icon == L"Warning_icon.svg") {
		m_notificationType = NotificationType::Warning;
		m_colorStripColor = UIPalette::Notification::Warning;
	}
	else {
		m_notificationType = NotificationType::Error;
		m_colorStripColor = UIPalette::Notification::Error;
	}

	m_notificationSize = float2(m_maxWidth, m_notificationHeight);
	m_titleBackgroundSize = float2(m_maxWidth, m_colorStripHeight);
	m_titleSize = calculateNotificationSize(title, titleFormat);
	m_textSize = calculateNotificationSize(text, titleFormat);
	/*
	if (m_titleSize.x < m_textSize.x) {
		m_notificationSize.x = m_titleSize.x;
		m_titleBackgroundSize.x = m_titleSize.x;
	}
	else {
		m_notificationSize.x = m_textSize.x;
		m_titleBackgroundSize.x = m_textSize.x;
	}*/

	m_notificationSize.x += m_iconGeneric.x;
	m_titleBackgroundSize.x += m_iconGeneric.x;
	m_UIPosition = UIPosition(position, m_notificationSize * scale, HorAlign::Left, VerAlign::Top);


	m_background = std::make_shared<UIRectangle>();
	m_background->setSolidFillColor(m_backgroundColor);
	m_colorStrip = std::make_shared<UIRectangle>();
	m_colorStrip->setSolidFillColor(m_colorStripColor);
	m_title = std::make_shared<Text>(UIPosition(), titleFormat, title);
	m_text = std::make_shared<Text>(UIPosition(), textFormat, text);
	m_icon = std::make_shared<SVGLoader>(UIPosition(), icon);

	m_UIRoot = std::make_shared<UIGroup>();
	UINode::addChild(m_UIRoot);
	m_UIRoot->setIsRootParent(true);

	//Add children
	m_UIRoot->addChild(m_background);
	m_background->addChild(m_colorStrip);
	m_colorStrip->addChild(m_title);
	if (m_icon != nullptr) {
		m_background->addChild(m_icon);
	}
	m_background->addChild(m_text);

	setTimeVisiable(secondsVisiable);
	refreshUI();
}



void Notification::setPosition(float2 position)
{
	m_UIPosition = UIPosition(position, m_UIPosition.getSize(), HorAlign::Left, VerAlign::Top);
}

// Function used for fading in and out of the widget
// Currently the class does this, but it can also be done manually
void Notification::setOpacity(float alpha)
{
	m_backgroundColor.m_opacity = alpha - 0.2f;
	m_colorStripColor.m_opacity = alpha - 0.2f;
	m_background->setSolidFillColor(m_backgroundColor);
	m_colorStrip->setSolidFillColor(m_colorStripColor);

	if (m_icon != nullptr)
		m_icon->setOpacity(alpha);

	m_title->setOpacity(alpha);
	m_text->setOpacity(alpha);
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
void Notification::update(float dt)
{
	updateTimeVisiable(dt);
	refreshUI();
}
