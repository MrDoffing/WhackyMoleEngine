#include "pch.h"
#include "ScoreUIState.h"
#include "Client.h"

ScoreUIState::ScoreUIState() : StateItem("ScoreUIState")
{
	std::shared_ptr<TextFormat> buttonFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);

	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonFormat, L"BACK", 10.0f);
	m_title = std::make_shared<Text>(GridPosition(GRID_X::X10, GRID_Y::Y20, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonFormat, L"SCORE BOARD");
}

void ScoreUIState::init()
{
}

void ScoreUIState::update(double dt)
{
	if (m_backButton->checkMouseClick())
	{
		Client::getInstance()->setPostMatch(false);
		pop_one(false);
	}
}

void ScoreUIState::draw()
{
}

void ScoreUIState::drawUI()
{
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();

	m_backButton->render();
	m_title->render();

	for (size_t i = 0; i < m_playerBoard.size(); i++)
	{
		m_playerBoard.at(i).playerName.render();
		m_playerBoard.at(i).playerScore.render();
	}

	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void ScoreUIState::play()
{
	Client::getInstance()->setGameOver(false);
}

void ScoreUIState::pause()
{
}

void ScoreUIState::restart()
{
}
