#include "pch.h"
#include "Notification.h"
#include "UITextFormats.h"
#include "UIPosition.h"



void Notification::scale()
{
	// Will scale later
}

void Notification::updatePosition()
{
	m_background->setUIPosition(m_UIPosition);
	m_colorStrip->setUIPosition(UIPosition(m_background->getPosition().getPosition(), m_titleBackgroundSize, HorAlign::Left, VerAlign::Top));

	if (m_icon != nullptr)
	{
		float2 iconPosition = float2(m_background->getPosition().getLeftEdge() + 100.0f, m_background->getPosition().getTopEdge());
		iconPosition.y = iconPosition.y + m_colorStrip->getPosition().getHeight() + ((m_background->getPosition().getHeight() - m_colorStrip->getPosition().getHeight()) * 0.5f);

		//The triangle and circle have different sizes
		if(m_notificationType = NotificationType::Warning){
			m_icon->setUIPosition(UIPosition(iconPosition, m_iconTriangleSize, HorAlign::Center, VerAlign::Center));
		}
		else {
			m_icon->setUIPosition(UIPosition(iconPosition, m_iconCircleSize, HorAlign::Center, VerAlign::Center));
		}
	}

	//float2 titlePosition = float2(m_UIPosition.getLeftEdge() + m_widthPadding * 2.0f + m_iconCircleSize.x, m_UIPosition.getTopEdge() + m_heightPadding + m_titleSize.y / 2.0f);
	float2 titlePosition = m_background->getPosition().getPosition() + float2(m_iconPadding.x, 0.0f);
	m_title->setUIPosition(UIPosition(titlePosition, m_titleSize, HorAlign::Left, VerAlign::Center));

	//float2 textPosition = float2(titlePosition.x, titlePosition.y + m_titleSize.y / 2.0f + m_titleTextPadding + m_textSize.y / 2.0f);
	float2 textPosition = m_background->getPosition().getPosition() + float2(m_iconPadding.x, m_titleBackgroundSize.y);
	m_text->setUIPosition(UIPosition(textPosition, m_textSize, HorAlign::Left, VerAlign::Center));

}

void Notification::updateTimeVisiable(double dt)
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

UIPosition Notification::calculatePosition(float2 position, std::wstring title, std::shared_ptr<TextFormat> titleFormat, std::wstring text, std::shared_ptr<TextFormat> textFormat)
{
	float2 titleSize = measureText(title, titleFormat->getFontName(), titleFormat->getFontSize(), m_notificationSize.x);
	if (titleSize.x > m_notificationSize.x)
	{
		titleSize.x = m_notificationSize.x;
	}

	float2 textSize = measureText(text, textFormat->getFontName(), textFormat->getFontSize(), m_notificationSize.x);
	if (textSize.x > m_notificationSize.x)
	{
		textSize.x = m_notificationSize.x;
	}

	float width = max(titleSize.x, textSize.x) + m_iconCircleSize.x + m_widthPadding * 3.0f;
	float height = titleSize.y + textSize.y + m_heightPadding * 2.0f + m_titleTextPadding;

	UIPosition UIposition = UIPosition(position, float2(width, height), HorAlign::Left, VerAlign::Top);


	return UIposition;
}



Notification::Notification(float2 position, std::wstring title, std::wstring text, std::wstring icon, float secondsVisiable) noexcept
{
	std::shared_ptr<TextFormat> titleFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 36.0f);
	std::shared_ptr<TextFormat> textFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 36.0f);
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

	//m_UIPosition = calculatePosition(position, title, titleFormat, text, textFormat);

	m_UIPosition = UIPosition(position, m_notificationSize, HorAlign::Left, VerAlign::Top);
	m_background = std::make_shared<UIRectangle>(m_UIPosition);
	m_background->setSolidFillColor(m_backgroundColor);

	m_colorStrip = std::make_shared<UIRectangle>(UIPosition(position, m_titleBackgroundSize, HorAlign::Left, VerAlign::Top));
	m_colorStrip->setSolidFillColor(m_colorStripColor);


	m_titleSize = measureText(title, titleFormat->getFontName(), titleFormat->getFontSize(), m_notificationSize.x);
	m_titleSize.x = m_notificationSize.x;
	float2 titlePosition = float2(m_iconPadding.x, 0.0f);
	m_title = std::make_shared<Text>(UIPosition(titlePosition, m_titleSize, HorAlign::Left, VerAlign::Top), titleFormat, title);
	m_title->setColor(UIPalette::Notification::Text);
	
	m_textSize = measureText(text, textFormat->getFontName(), textFormat->getFontSize(), m_notificationSize.x);
	m_textSize.x = m_notificationSize.x;
	float2 textPosition = float2(m_iconPadding.x, m_titleBackgroundSize.y);
	m_text = std::make_shared<Text>(UIPosition(textPosition, m_textSize, HorAlign::Left, VerAlign::Center), textFormat, text);
	

	float2 iconPosition = float2(m_background->getPosition().getLeftEdge() + 100.0f, m_background->getPosition().getTopEdge());
	//The triangle and circle have different sizes
	if (m_notificationType = NotificationType::Warning) {
		m_icon = std::make_shared<SVGLoader>(UIPosition(iconPosition, m_iconTriangleSize, HorAlign::Center, VerAlign::Center), icon);
	}
	else {
		m_icon = std::make_shared<SVGLoader>(UIPosition(iconPosition, m_iconCircleSize, HorAlign::Center, VerAlign::Center), icon);
	}

	//Set up Hirachy
	m_UIRoot = std::make_shared<UIGroup>();
	UINode::addChild(m_UIRoot);

	m_UIRoot->addChild(m_background);
	m_background->addChild(m_colorStrip);
	m_colorStrip->addChild(m_title);
	if (m_icon != nullptr) {
		m_background->addChild(m_icon);
	}
	m_background->addChild(m_text);
	setTimeVisiable(secondsVisiable);
}



void Notification::setPosition(float2 position)
{
	UIPosition oldPosition = m_UIPosition;
	m_UIPosition = UIPosition(position, m_UIPosition.getSize(), HorAlign::Left, VerAlign::Top);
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
	m_colorStripColor.m_opacity = alpha - 0.2f;
	m_background->setSolidFillColor(m_backgroundColor);
	m_colorStrip->setSolidFillColor(m_colorStripColor);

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
