#include "pch.h"
#include "PauseMenu.h"

PauseMenu::PauseMenu()
{
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);

	m_settingsButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y8, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"SETTINGS", 10.0f);
	m_controlsButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y10, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"CONTROLS", 10.0f);
	m_exitButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y12, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"MAIN MENU", 10.0f);
}

PauseMenu::~PauseMenu()
{
}

void PauseMenu::update()
{
}

void PauseMenu::drawUI()
{
	m_settingsButton->render();
	m_controlsButton->render();
	m_exitButton->render();
}

bool PauseMenu::settingsButtonPressed()
{
	return m_settingsButton->checkMouseClick();
}

bool PauseMenu::controlsButtonPressed()
{
	return m_controlsButton->checkMouseClick();
}

bool PauseMenu::backButtonPressed()
{
	return m_exitButton->checkMouseClick();
}
