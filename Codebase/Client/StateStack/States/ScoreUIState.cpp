#include "pch.h"
#include "ScoreUIState.h"

int playerScoreComparison(const void* A, const void* B)
{
	Client::PlayerScores* PSA = (Client::PlayerScores*)A;
	Client::PlayerScores* PSB = (Client::PlayerScores*)B;
	int comparison = PSB->bankedScore - PSA->bankedScore;
	if (comparison == 0) {
		comparison = PSB->inventoryScore - PSA->inventoryScore;
	}
	return comparison;
}

ScoreUIState::ScoreUIState() : StateItem("ScoreUIState")
{
	std::shared_ptr<TextFormat> buttonFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);

	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonFormat, L"BACK", 10.0f);
	m_title = std::make_shared<Text>(GridPosition(GRID_X::X5, GRID_Y::Y2, 150.0f, 50.0f, GRID_POSITION_TYPE::TOP_LEFT), buttonFormat, L"SCORE BOARD");

	m_playerBoard.reserve(8);
	for (size_t i = 0; i < 8; i++)
	{
		int offset = 2 + (2 * (int)i);
		m_playerBoard.push_back(ScoreBoard());
		m_playerBoard.at(i).playerName = std::make_shared<Text>(GridPosition(GRID_X::X5, (GRID_Y)offset, 150.f, 50.0f, GRID_POSITION_TYPE::TOP_LEFT), buttonFormat, L"");
		m_playerBoard.at(i).bankScore = std::make_shared<Text>(GridPosition(GRID_X::X8, (GRID_Y)offset, 150.f, 50.0f, GRID_POSITION_TYPE::TOP_LEFT), buttonFormat, L"");
		m_playerBoard.at(i).inventoryScore = std::make_shared<Text>(GridPosition(GRID_X::X11, (GRID_Y)offset, 150.f, 50.0f, GRID_POSITION_TYPE::TOP_LEFT), buttonFormat, L"");
	}
}

void ScoreUIState::init()
{
}

void ScoreUIState::update(double dt)
{
	Client::PlayerScores* playerScores = Client::getInstance()->getScoreBoard();

	qsort(playerScores, 8, sizeof(Client::PlayerScores), playerScoreComparison);

	for (size_t i = 0; i < 8; i++)
	{
		m_playerBoard.at(i).playerName->changeText(playerScores->playerName);
		m_playerBoard.at(i).bankScore->changeText(std::to_wstring(playerScores->bankedScore));
		m_playerBoard.at(i).inventoryScore->changeText(std::to_wstring(playerScores->inventoryScore));
	}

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

	for (size_t i = 0; i < 8; i++)
	{
		m_playerInfo[i]->render();
	}

	for (size_t i = 0; i < m_playerBoard.size(); i++)
	{
		m_playerBoard.at(i).playerName->render();
		m_playerBoard.at(i).bankScore->render();
		m_playerBoard.at(i).inventoryScore->render();
	}

	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void ScoreUIState::play()
{
	Client::getInstance()->setGameOver(false);

	for (size_t i = 0; i < 8; i++)
	{
		m_playerInfo[i]->changeText(L"");
	}
}

void ScoreUIState::pause()
{
}

void ScoreUIState::restart()
{
}
