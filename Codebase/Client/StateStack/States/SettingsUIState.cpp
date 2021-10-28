#include "pch.h"
#include "SettingsUIState.h"

SettingsUIState::SettingsUIState() : StateItem("SettingsUIState")
{
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 120.0f);

	m_title = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y1, 1000.0f, 150.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"Settings");

	m_backButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y20, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"BACK", 10.0f);
}

void SettingsUIState::init()
{
}

void SettingsUIState::update(double dt)
{
	if (m_backButton->checkMouseClick())
	{
		pop_one(false);
	}
}

void SettingsUIState::draw()
{
}

void SettingsUIState::drawUI()
{
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();

	m_title->render();
	m_backButton->render();

	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void SettingsUIState::play()
{
}

void SettingsUIState::pause()
{
}

void SettingsUIState::restart()
{
}
