#include "pch.h"
#include "ScoreUIState.h"

ScoreUIState::ScoreUIState() : StateItem("ScoreUIState")
{
	std::shared_ptr<TextFormat> buttonFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);

	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonFormat, L"BACK", 10.0f);
}

void ScoreUIState::init()
{
}

void ScoreUIState::update(double dt)
{
	if (m_backButton->checkMouseClick())
	{
		pop_one(false);
	}
}

void ScoreUIState::draw()
{
}

void ScoreUIState::drawUI()
{
	m_backButton->render();
}

void ScoreUIState::play()
{
}

void ScoreUIState::pause()
{
}

void ScoreUIState::restart()
{
}
