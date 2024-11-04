#include "pch.h"
#include "PauseMenu.h"
#include "Controls.h"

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
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);

	m_settingsButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y8, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"SETTINGS", 10.0f);
	m_controlsButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y10, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"HOW TO PLAY", 10.0f);
	m_exitButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y12, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"LEAVE", 10.0f);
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
	m_settingsButton->render();
	m_controlsButton->render();
	m_exitButton->render();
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
