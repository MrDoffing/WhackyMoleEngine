#include "pch.h"
#include "PauseMenu.h"
#include "Controls.h"
#include "Localization.h"

void PauseMenu::updateHover()
{
	if (m_selectedButton == 0)
	{
		m_settingsButton->setGamepadHover(true);
		m_controlsButton->setGamepadHover(false);
		m_exitButton->setGamepadHover(false);
	}
	else if (m_selectedButton == 1)
	{
		m_settingsButton->setGamepadHover(false);
		m_controlsButton->setGamepadHover(true);
		m_exitButton->setGamepadHover(false);
	}
	else if (m_selectedButton == 2)
	{
		m_settingsButton->setGamepadHover(false);
		m_controlsButton->setGamepadHover(false);
		m_exitButton->setGamepadHover(true);
	}
}

PauseMenu::PauseMenu()
{
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General, 30.0f);

	const float2 screenSize((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);

	m_mainGroup = std::make_shared<UIGroup>();
	m_mainGroup->setIsRootParent(true);
	m_mainGroup->setTranslation(screenSize / 2.f);
	m_settingsButton = std::make_shared<Button>(GridPosition(float2(0.f, -50.f), float2(300.0f, 45.0f)), buttonTextFormat, Localization::getInstance().getWString(L"ui.pause.settings"), 10.0f);
	m_mainGroup->addChild(m_settingsButton);
	m_controlsButton = std::make_shared<Button>(GridPosition(float2(0.f, 0.f), float2(300.0f, 45.0f)), buttonTextFormat, Localization::getInstance().getWString(L"ui.pause.how_to_play"), 10.0f);
	m_mainGroup->addChild(m_controlsButton);
	m_exitButton = std::make_shared<Button>(GridPosition(float2(0.f, 50.f), float2(300.0f, 45.0f)), buttonTextFormat, Localization::getInstance().getWString(L"ui.pause.leave"), 10.0f);
	m_mainGroup->addChild(m_exitButton);
}

PauseMenu::~PauseMenu()
{
}

void PauseMenu::update()
{
	if (Controls::usingGamePad())
	{
		if (m_selectedButton == -1) {
			m_selectedButton = 0;
			updateHover();
		}
		if (GP::getInstance()->gamePadPressed(GamePadButton::D_DOWN)) {
			m_selectedButton = min(m_selectedButton + 1, 2);
			updateHover();
		}
		if (GP::getInstance()->gamePadPressed(GamePadButton::D_UP)) {
			m_selectedButton = max(m_selectedButton - 1, 0);
			updateHover();
		}
	}
}

void PauseMenu::drawUI()
{
	m_mainGroup->render();
}

bool PauseMenu::settingsButtonPressed()
{
	if (Controls::usingGamePad() && m_selectedButton == 0)
	{
		if (GP::getInstance()->gamePadPressed(GamePadButton::A))
			m_settingsButton->setGamepadDown(true);
		if (GP::getInstance()->gamePadReleased(GamePadButton::A))
		{
			m_settingsButton->setGamepadDown(false);
			return true;
		}
		return false;
	}
	else
		return m_settingsButton->checkMouseClick();
}

bool PauseMenu::controlsButtonPressed()
{
	if (Controls::usingGamePad() && m_selectedButton == 1)
	{
		if (GP::getInstance()->gamePadPressed(GamePadButton::A))
			m_controlsButton->setGamepadDown(true);
		if (GP::getInstance()->gamePadReleased(GamePadButton::A))
		{
			m_controlsButton->setGamepadDown(false);
			return true;
		}
		return false;
	}
	else
		return m_controlsButton->checkMouseClick();
}

bool PauseMenu::backButtonPressed()
{
	if (Controls::usingGamePad() && m_selectedButton == 2)
	{
		if (GP::getInstance()->gamePadPressed(GamePadButton::A))
			m_exitButton->setGamepadDown(true);
		if (GP::getInstance()->gamePadReleased(GamePadButton::A))
		{
			m_exitButton->setGamepadDown(false);
			return true;
		}
		return false;
	}
	else
		return m_exitButton->checkMouseClick();
}
