#include "pch.h"
#include "_UIWidgets.h"
#include "Network.h"
#include "UITextFormats.h"
#include "TimeLimitUI.h"

void TimeLimitUI::scale()
{
	//Will do later
}

void TimeLimitUI::update()
{
	//position update
}

void TimeLimitUI::draw(const D2D1::Matrix3x2F& transform)
{
	m_UIRoot->render();
}

TimeLimitUI::TimeLimitUI() noexcept
{
	float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_UIRoot = std::make_shared<UIGroup>();
	m_UIRoot->setTranslation(screenSize.x / 2.0f, 0.f);
	m_UIRoot->setIsRootParent(true);

	float2 baseCoordinates = float2(0.0f, m_screenPaddingTop);
	m_background = std::make_shared<UIRectangle>(GridPosition(baseCoordinates, m_backgroundSize, HorAlign::Center, VerAlign::Top));
	m_background->setSolidFillColor(Color(0x251F25, 1.0f));
	m_UIRoot->addChild(m_background);

	float2 textBackgroundSize = float2(m_backgroundSize.x - (m_textPadding * 2.0f), m_backgroundSize.y);

	m_timeText = std::make_shared<Text>(
		GridPosition(baseCoordinates, textBackgroundSize, HorAlign::Center, VerAlign::Top),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			m_fontSize,
			DWRITE_TEXT_ALIGNMENT_LEADING,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L"TIME:"
	);
	m_timeText->setColor(UIPalette::White);
	m_background->addChild(m_timeText);

	m_timeLimitText = std::make_shared<Text>(
		GridPosition(baseCoordinates, textBackgroundSize, HorAlign::Center, VerAlign::Top),
		UITextFormats::CreateFormat(
			UIFonts::GameUI::General,
			m_fontSize,
			DWRITE_TEXT_ALIGNMENT_TRAILING,
			DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
		L"00:00:"
	);
	m_timeLimitText->setColor(UIPalette::White);
	m_background->addChild(m_timeLimitText);


	float2 iconCoordinates = float2(0.0f, m_screenPaddingTop + - m_iconPadding + (m_backgroundSize.y * 0.5f)); //I want to place it not quite in the middle of the background
	m_clockIcon = std::make_shared<SVGLoader>(GridPosition(iconCoordinates, m_iconSize, HorAlign::Center, VerAlign::Center), L"Timer.svg");
	m_timeLimitIcon = std::make_shared<SVGLoader>(GridPosition(iconCoordinates, m_iconSize, HorAlign::Center, VerAlign::Center), L"time8_8.svg");
	m_background->addChild(m_clockIcon);
	m_clockIcon->addChild(m_timeLimitIcon);

	//m_timeLimitVisual = std::make_shared<UIShape>();
	//m_timeLimitVisual->setSolidFillColor(Color(UIPalette::Purple));
	//m_timeLimitVisual->setGridPosition(GridPosition(iconCoordinates, m_iconSize, HorAlign::Center, VerAlign::Center));
	//m_timeLimitVisual->createSingleUseShape(float2(0,100.0f), float2(0,200.0f), float2(1.0f,1.0f), 0.0f);
	//m_clockIcon->addChild(m_timeLimitVisual);
}

void TimeLimitUI::calculateTimeLimit(int seconds)
{
	Network::getInstance()->getLobbyManager().getLobby().getLobbySettings().gameTime * 60;

	I_LobbyCom& lobbyCom = Network::getInstance()->getLobbyManager().getLobby();

	//Calculate time for the string
	std::wstring minutesLeft = std::to_wstring(seconds / 60);
	std::wstring secondsLeft = std::to_wstring(seconds % 60);
	if (secondsLeft.size() < 2)
	{
		secondsLeft = L"0" + secondsLeft;
	}
	if (minutesLeft.size() < 2)
	{
		minutesLeft = L"0" + minutesLeft;
	}

	// Calculate time for the icon
	float2 iconCoordinates = float2(0.0f, m_screenPaddingTop + -m_iconPadding + (m_backgroundSize.y * 0.5f)); //I want to place it not quite in the middle of the background
	float gameTime = (float)(Network::getInstance()->getLobbyManager().getLobby().getLobbySettings().gameTime * 60);
	if (seconds < m_timeIntervalCounter * (gameTime / 8.0f))
	{
		m_timeLimitIcon->load(L"time" + std::to_wstring(m_timeIntervalCounter) + L"_8.svg");
		m_timeIntervalCounter--;
	}

	m_timeLimitText->setText(minutesLeft + L":" + secondsLeft);
}
