#include "pch.h"
#include "ControlsUIState.h"

ControlsUIState::ControlsUIState() : StateItem("ControlsUIState")
{
	std::wstring instructions = L"1. Collect minerals to showcase you are the best mole digger.\n";

	// UI
	std::shared_ptr<TextFormat> largeTitleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 120.0f);
	m_title = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y1, 1000.0f, 150.0f, GRID_POSITION_TYPE::CENTER), largeTitleTextFormat, L"Controls");

	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	//titleTextFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_howToPlayTitle = std::make_unique<Text>(GridPosition(GRID_X::X1, GRID_Y::Y1, 300.0f, 150.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"How to play");
	//titleTextFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
	m_controlsTitle = std::make_unique<Text>(GridPosition(GRID_X::X15, GRID_Y::Y1, 300.0f, 150.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"Controls");

	std::shared_ptr<TextFormat> mainTextFormat = std::make_shared<TextFormat>(L"Blogger Sans", 30.0f);
	mainTextFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_howToPlay = std::make_unique<Text>(GridPosition(GRID_X::X15, GRID_Y::Y1, 300.0f, 150.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, instructions);

	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_backButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y20, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"BACK", 10.0f);
}

void ControlsUIState::init()
{
}

void ControlsUIState::update(double dt)
{
	if (m_backButton->checkMouseClick())
	{
		pop_one(false);
	}
}

void ControlsUIState::draw()
{
}

void ControlsUIState::drawUI()
{
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();

	m_title->render();
	m_howToPlayTitle->render();
	m_controlsTitle->render();
	m_howToPlay->render();
	m_backButton->render();

	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void ControlsUIState::play()
{
}

void ControlsUIState::pause()
{
}

void ControlsUIState::restart()
{
}
