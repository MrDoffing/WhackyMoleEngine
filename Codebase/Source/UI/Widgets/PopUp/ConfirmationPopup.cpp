#include "pch.h"
#include "_UIWidgets.h"
#include "UITextFormats.h"
#include "GamePadHandler.h"
#include "ConfirmationPopup.h"
#include "Localization.h"

void ConfirmationPopup::draw(const D2D1::Matrix3x2F& transform)
{

}

ConfirmationPopup::ConfirmationPopup(std::wstring text, float2 popUpSize)
{
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);
	float2 pos = screenSize * 0.5;

	m_UIRoot = std::make_shared<UIGroup>();
	UINode::addChild(m_UIRoot);
	m_UIRoot->setTranslation(pos);
	m_UIRoot->setIsRootParent(true);

	m_screenShadow = std::make_shared<UIRectangle>(GridPosition(float2(0.0f, 0.0f), screenSize, HorAlign::Center, VerAlign::Center));
	m_screenShadow->setSolidFillColor(UIPalette::PopUp::ScreenShadow);
	//m_UIRoot->addChild(m_screenShadow); //put back once scaling is fixed

	float2 size = popUpSize;
	m_background = std::make_shared<UIRectangle>(GridPosition(float2(0.0f, 0.0f), size, HorAlign::Center, VerAlign::Center));
	m_background->setSolidFillColor(UIPalette::PopUp::Background);

	m_frame = std::make_shared<UIShape>();
	m_frame->setSolidFillColor(UIPalette::PopUp::Border);
	m_frame->createShape({
	float2(-(size.x * 0.5f) - m_borderPadding,  -(size.y * 0.5f) - m_borderPadding),			//top left
	float2(-(size.x * 0.5f) - (m_borderPadding * 0.75f), 0.0f),									//inset
	float2(-(size.x * 0.5f) - m_borderPadding, (size.y * 0.5f) + m_borderPadding),				//bottom left
	float2(0.0f, (size.y * 0.5f) + (m_borderPadding * 0.75f)),									//inset
	float2((size.x * 0.5f) + m_borderPadding, (size.y * 0.5f) + m_borderPadding),				//bottom right
	float2((size.x * 0.5f) + (m_borderPadding * 0.75f), 0.0f),									//inset
	float2((size.x * 0.5f) + m_borderPadding, -(size.y * 0.5f) - m_borderPadding),				//top right
	float2(0.0f, -(size.y * 0.5f) - (m_borderPadding * 0.75f)),									//inset
		});
	m_UIRoot->addChild(m_frame);
	m_frame->addChild(m_background);



	const float2 textArea = float2(size.x - (m_textPadding * 2.0f), (size.y * 0.5f) - m_textPadding);
	pos = float2(0.0f, -(size.y * 0.5f) + (textArea.y * 0.5f) + m_textPadding);

	m_text = std::make_shared<Text>(
		GridPosition(pos, textArea, HorAlign::Center, VerAlign::Center),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			m_fontSize,
			DWRITE_TEXT_ALIGNMENT_LEADING,
			DWRITE_PARAGRAPH_ALIGNMENT_NEAR),
		text
	);
	m_text->setColor(UIPalette::PopUp::Text);
	m_background->addChild(m_text);

	const float buttonRoundness = 12.5f;
	const float buttonShadow = 10.f;
	const float2 m_buttonSize = float2(120.0f, 50.0f);
	const float2 noButtonOffset = float2(-(size.x * 0.5f) + m_textPadding, (size.y * 0.5f) - m_textPadding - buttonShadow);
	const float2 yesButtonOffset  = float2((size.x * 0.5f) - m_textPadding, (size.y * 0.5f) - m_textPadding - buttonShadow);

	m_yesButton = std::make_shared<UIButton>(
		GridPosition(
			yesButtonOffset,
			m_buttonSize, 
			HorAlign::Right, VerAlign::Bottom)
	);
	m_yesButton->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General, m_fontSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), Localization::getWString(L"ui.common.yes"));
	m_yesButton->setColor(UIPalette::Button::Standard::Base, UIPalette::Button::Standard::Shadow, UIPalette::Button::Standard::Text);
	m_yesButton->setShadowOffset(buttonShadow);
	m_yesButton->setEdgeRoundess(buttonRoundness);
	m_yesButton->init();

	m_background->addChild(m_yesButton);


	m_noButton = std::make_shared<UIButton>(
		GridPosition(
			noButtonOffset,
			m_buttonSize,
			HorAlign::Left, VerAlign::Bottom)
	);
	m_noButton->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General, m_fontSize, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), Localization::getWString(L"ui.common.no"));
	m_noButton->setColor(UIPalette::Button::Back::Base, UIPalette::Button::Back::Shadow, UIPalette::Button::Back::Text);
	m_noButton->setShadowOffset(buttonShadow);
	m_noButton->setEdgeRoundess(buttonRoundness);
	m_noButton->init();

	m_background->addChild(m_noButton);


}



void ConfirmationPopup::updateButtons(double dt)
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


