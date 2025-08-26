#include "pch.h"
#include "_UIWidgets.h"
#include "UITextFormats.h"
#include "GamePadHandler.h"
#include "ConfirmationPopup.h"
#include "Localization.h"



void ConfirmationPopup::draw(const D2D1::Matrix3x2F& transform)
{
}



ConfirmationPopup::ConfirmationPopup(std::wstring text, float2 size)
{
	m_backgroundSize = size;

	m_UIRoot = std::make_shared<UIGroup>();
	UINode::addChild(m_UIRoot);

	m_background = std::make_shared<UIRectangle>(GridPosition(float2::Zero, m_backgroundSize, HorAlign::Center, VerAlign::Center));
	m_background->setSolidFillColor(UIPalette::Purple);
	m_background->setSolidOutline(UIPalette::CarrotOrange, 3.0f);
	m_background->setRoundness(20.0f);
	m_UIRoot->addChild(m_background);

	const float2 textOffset = float2(0.0f, -50.0f );
	const float2 textArea = float2(m_backgroundSize.x - 50.0f, m_backgroundSize.y - 250.0f );

	m_text = std::make_shared<Text>(
		GridPosition(
			textOffset,
			textArea,
			HorAlign::Center, VerAlign::Center),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			32.0f,
			DWRITE_TEXT_ALIGNMENT_CENTER,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		text
	);
	m_UIRoot->addChild(m_text);

	const float buttonShadow = 5.f;
	const float2 yesButtonOffset = float2(100.0f - m_backgroundSize.x / 2.0f, m_backgroundSize.y / 2.0f - 100.0f);
	const float2 noButtonOffset  = float2(m_backgroundSize.x / 2.0f - 100.0f, m_backgroundSize.y / 2.0f - 100.0f);

	m_yesButton = std::make_shared<UIButton>(
		GridPosition(
			yesButtonOffset,
			buttonSize, 
			HorAlign::Left, VerAlign::Center)
	);
	m_yesButton->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General, 32.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), Localization::getWString(L"ui.common.yes"));
	m_yesButton->setShadowOffset(buttonShadow);
	m_yesButton->setColor(UIPalette::V2::Orange, UIPalette::V2::DarkOrange, UIPalette::White);
	m_yesButton->setEdgeRoundess(8.f);
	m_yesButton->init();
	m_UIRoot->addChild(m_yesButton);


	m_noButton = std::make_shared<UIButton>(
		GridPosition(
			noButtonOffset,
			buttonSize, 
			HorAlign::Right, VerAlign::Center)
	);
	m_noButton->setText(UITextFormats::CreateFormat(UIFonts::GameUI::General, 32.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER), Localization::getWString(L"ui.common.no"));
	m_noButton->setShadowOffset(buttonShadow);
	m_noButton->setColor(UIPalette::V2::Orange, UIPalette::V2::DarkOrange, UIPalette::White);
	m_noButton->setEdgeRoundess(8.f);
	m_noButton->init();
	m_UIRoot->addChild(m_noButton);


}



void ConfirmationPopup::updateButtons(double dt)
{
	if (isVisible())
	{
		std::cout << "t";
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


