#include "pch.h"
#include "_UIWidgets.h"
#include "UITextFormats.h"
#include "GamePadHandler.h"
#include "ConfirmationPopup.h"
#include "Localization.h"

void ConfirmationPopup::refreshUI()
{
	float scale = getGlobalScale();
	float2 position = m_UIPosition.getPosition();
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	m_screenShadow->setUIPosition(UIPosition(float2(0.0f, 0.0f), screenSize, HorAlign::Left, VerAlign::Top));
	
	m_frame->setTranslation(screenSize * 0.5f);
	m_frame->createShape({
			float2(-(m_popUpSize.x * 0.5f) - m_borderPadding,  -(m_popUpSize.y * 0.5f) - m_borderPadding) * scale,			//top left
			float2(-(m_popUpSize.x * 0.5f) - (m_borderPadding * 0.75f), 0.0f) * scale,										//inset
			float2(-(m_popUpSize.x * 0.5f) - m_borderPadding, (m_popUpSize.y * 0.5f) + m_borderPadding) * scale,			//bottom left
			float2(0.0f, (m_popUpSize.y * 0.5f) + (m_borderPadding * 0.75f)) * scale,										//inset
			float2((m_popUpSize.x * 0.5f) + m_borderPadding, (m_popUpSize.y * 0.5f) + m_borderPadding) * scale,				//bottom right
			float2((m_popUpSize.x * 0.5f) + (m_borderPadding * 0.75f), 0.0f) * scale,										//inset
			float2((m_popUpSize.x * 0.5f) + m_borderPadding, -(m_popUpSize.y * 0.5f) - m_borderPadding) * scale,			//top right
			float2(0.0f, -(m_popUpSize.y * 0.5f) - (m_borderPadding * 0.75f)) * scale,										//inset
		});

	m_background->setUIPosition(UIPosition(float2(0.0f, 0.0f), m_popUpSize * scale, HorAlign::Center, VerAlign::Center));

	m_TextFormat->setFontSize(m_fontSize * scale);
	m_textArea = float2(m_popUpSize.x - (m_textPadding * 2.0f), (m_popUpSize.y * 0.5f) - m_textPadding);
	m_text->setUIPosition(UIPosition(float2(0.0f, -(m_popUpSize.y * 0.5f) + (m_textArea.y * 0.5f) + m_textPadding) * scale, m_textArea * scale, HorAlign::Center, VerAlign::Center));
	m_text->setFormat(m_TextFormat);

	m_buttonTextFormat->setFontSize(m_fontSize * scale);
	const float2 noButtonOffset = float2(-(m_popUpSize.x * 0.5f) + m_textPadding, (m_popUpSize.y * 0.5f) - m_textPadding - m_buttonShadow);
	const float2 yesButtonOffset = float2((m_popUpSize.x * 0.5f) - m_textPadding, (m_popUpSize.y * 0.5f) - m_textPadding - m_buttonShadow);

	m_yesButton->setUIPosition(UIPosition(yesButtonOffset * scale, m_buttonSize * scale, HorAlign::Right, VerAlign::Bottom));
	m_yesButton->setShadowOffset(m_buttonShadow * scale);
	m_yesButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_yesButton->init();

	m_noButton->setUIPosition(UIPosition(noButtonOffset * scale, m_buttonSize * scale, HorAlign::Left, VerAlign::Bottom));
	m_noButton->setShadowOffset(m_buttonShadow * scale);
	m_noButton->setEdgeRoundess(m_buttonRoundness * scale);
	m_noButton->init();
}

ConfirmationPopup::ConfirmationPopup(std::wstring text, float2 popUpSize)
{
	m_root = std::make_shared<UIGroup>();
	UINode::addChild(m_root);
	m_root->setIsRootParent(true);

	m_popUpSize = popUpSize;

	m_screenShadow = std::make_shared<UIRectangle>();
	m_screenShadow->setSolidFillColor(UIPalette::PopUp::ScreenShadow);
	m_root->addChild(m_screenShadow);

	float2 size = popUpSize;
	m_background = std::make_shared<UIRectangle>();
	m_background->setSolidFillColor(UIPalette::PopUp::Background);

	m_frame = std::make_shared<UIShape>();
	m_frame->setSolidFillColor(UIPalette::PopUp::Border);
	m_root->addChild(m_frame);
	m_frame->addChild(m_background);

	m_TextFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General(), m_fontSize, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
	m_text = std::make_shared<Text>(UIPosition(), m_TextFormat, text);
	m_text->setColor(UIPalette::PopUp::Text);
	m_background->addChild(m_text);


	m_buttonTextFormat = UITextFormats::CreateFormat(UIFonts::GameUI::General(), m_fontSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_yesButton = std::make_shared<UIButton>();
	m_yesButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.common.yes"));
	m_yesButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_background->addChild(m_yesButton);


	m_noButton = std::make_shared<UIButton>();
	m_noButton->setText(m_buttonTextFormat, Localization::getWString(L"ui.common.no"));
	m_noButton->setColor(UIPalette::Button::Back::Base, UIPalette::Button::Back::Shadow, UIPalette::Button::Back::Text);
	m_background->addChild(m_noButton);

	setUIPosition(UIPosition());
}



void ConfirmationPopup::updateButtons(float dt)
{
	if (isVisible())
	{
		m_yesButton->updateInteraction(dt);
		m_noButton->updateInteraction(dt);

		if ((m_yesButton->checkMouseIntersection() && IO::mouseReleased(IO::LEFT)) || GP::getInstance()->gamePadReleased(GamePadButton::A))
			m_yesButton->setPressed(true);
		else
			m_yesButton->setPressed(false);

		if ((m_noButton->checkMouseIntersection() && IO::mouseReleased(IO::LEFT)) || Controls::controlReleased(Controls::BACK))
			m_noButton->setPressed(true);
		else
			m_noButton->setPressed(false);
	}
}



void ConfirmationPopup::setText(std::wstring text)
{
	m_text->setText(text);
}

std::wstring ConfirmationPopup::getText() const
{
	return m_text->getText();
}

void ConfirmationPopup::setTextFormat(std::shared_ptr<TextFormat> format)
{
	m_text->setFormat(format);
}



bool ConfirmationPopup::isYesButtonPressed() const
{
	return isVisible() && m_yesButton->isPressed();
}

bool ConfirmationPopup::isNoButtonPressed() const
{
	return isVisible() && m_noButton->isPressed();
}

void ConfirmationPopup::setYesButtonPressed(bool pressed)
{
	m_yesButton->setPressed(pressed);
}

void ConfirmationPopup::setNoButtonPressed(bool pressed)
{
	m_noButton->setPressed(pressed);
}


