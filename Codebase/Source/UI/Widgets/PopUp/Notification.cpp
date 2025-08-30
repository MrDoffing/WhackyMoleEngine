#include "pch.h"
#include "Notification.h"
#include "UITextFormats.h"
#include "UIPosition.h"


void Notification::refreshUI()
{
	m_localScale = 1.0f;
	float scale = m_localScale * m_globalScale;

	//The backgrounds
	m_background->setUIPosition(UIPosition(m_UIPosition.getPosition(), m_notificationSize * scale, HorAlign::Left, VerAlign::Top));
	m_colorStrip->setUIPosition(UIPosition(m_UIPosition.getPosition(), m_titleBackgroundSize * scale, HorAlign::Left, VerAlign::Top));

	//The icon
	if (m_icon != nullptr)
	{
		float2 iconPosition = m_UIPosition.getPosition() + float2((m_iconPadding.x * scale) * 0.5f, m_colorStrip->getUIPosition().getHeight() + (m_iconPadding.y * scale) * 0.5f);
		//The triangle and circle have different sizes
		if (m_notificationType = NotificationType::Warning) {
			m_icon->setUIPosition(UIPosition(iconPosition, m_iconTriangleSize * scale, HorAlign::Center, VerAlign::Center));
			m_icon->refreshUI();
		}
		else {
			m_icon->setUIPosition(UIPosition(iconPosition, m_iconCircleSize * scale, HorAlign::Center, VerAlign::Center));
			m_icon->refreshUI();
		}
	}

	//The text;
	float2 titlePosition = m_UIPosition.getPosition() + float2(m_iconPadding.x * scale, 0.0f);
	float2 titleSize = m_colorStrip->getUIPosition().getSize() - float2(m_iconPadding.x * scale, 0.0f);
	m_title->setUIPosition(UIPosition(titlePosition, titleSize, HorAlign::Left, VerAlign::Top));
	m_title->setFontSize(m_fontSize * scale);
	m_title->refreshUI();

	float2 textPosition = m_UIPosition.getPosition() + float2(m_iconPadding.x * scale, m_colorStrip->getUIPosition().getHeight());
	float2 textSize = m_background->getUIPosition().getSize() - float2(m_iconPadding.x * scale, m_colorStrip->getUIPosition().getHeight());
	m_text->setUIPosition(UIPosition(textPosition, textSize, HorAlign::Left, VerAlign::Top));
	m_text->setFontSize(m_fontSize * scale);
	m_text->refreshUI();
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
void Notification::update(double dt)
{
	updateTimeVisiable(dt);
	refreshUI();
}
