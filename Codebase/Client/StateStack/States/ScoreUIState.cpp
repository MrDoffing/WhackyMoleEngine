#include "pch.h"
#include "ScoreUIState.h"
#include "GamePadHandler.h"

int playerScoreComparison(const void* A, const void* B)
{
	ServerToClient::ScoreBoardEntry* PSA = (ServerToClient::ScoreBoardEntry*)A;
	ServerToClient::ScoreBoardEntry* PSB = (ServerToClient::ScoreBoardEntry*)B;
	int comparison = PSB->bankedScore - PSA->bankedScore;
	if (comparison == 0) {
		comparison = PSB->inventoryScore - PSA->inventoryScore;
	}
	return comparison;
}

bool ScoreUIState::checkIfSorted(ServerToClient::ScoreBoardEntry* scoreBoard, int numberOfEntries)
{
	bool sorted = true;
	for (int i = 0; i < numberOfEntries - 1; i++)
	{
		if (scoreBoard[i].bankedScore < scoreBoard[i + 1].bankedScore)
		{
			sorted = false;
			break;
		}
		else if (scoreBoard[i].bankedScore == scoreBoard[i + 1].bankedScore)
		{
			if (scoreBoard[i].inventoryScore < scoreBoard[i + 1].inventoryScore)
			{
				sorted = false;
				break;
			}
		}
	}
	return sorted;
}

ScoreUIState::ScoreUIState() : StateItem("ScoreUIState")
{
	std::shared_ptr<TextFormat> buttonFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 50.0f);
	titleTextFormat->changeTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

	int colorGrid = 20;
	int nameGrid = 4;
	int scoreGrid = 10;
	int inventoryGrid = 16;

	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonFormat, L"BACK", 10.0f);
	m_title = std::make_shared<Text>(GridPosition(GRID_X::X10, GRID_Y::Y1, 300.0f, 50.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"SCORE BOARD");

	m_nameText = std::make_shared<Text>(GridPosition((GRID_X)nameGrid, GRID_Y::Y5, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"NAME");
	m_bankText = std::make_shared<Text>(GridPosition((GRID_X)scoreGrid, GRID_Y::Y5, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"SCORE");
	m_inventoryText = std::make_shared<Text>(GridPosition((GRID_X)inventoryGrid, GRID_Y::Y5, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"INVENTORY");

	m_playerBoard.reserve(8);
	for (size_t i = 0; i < 8; i++)
	{
		int offset = 7 + (2 * (int)i);
		m_playerBoard.push_back(ScoreBoard());
		m_playerBoard.at(i).playerColor = std::make_unique<PlainSquare>(GridPosition((GRID_X)colorGrid, (GRID_Y)offset, 20.0f, 20.0f, GRID_POSITION_TYPE::CENTER));
		m_playerBoard.at(i).playerName = std::make_shared<Text>(GridPosition((GRID_X)nameGrid, (GRID_Y)offset, 300.0f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"");
		m_playerBoard.at(i).bankScore = std::make_shared<Text>(GridPosition((GRID_X)scoreGrid, (GRID_Y)offset, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"");
		m_playerBoard.at(i).inventoryScore = std::make_shared<Text>(GridPosition((GRID_X)inventoryGrid, (GRID_Y)offset, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"");
		m_playerBoard.at(i).playerColor->changeRoundness(5.0f);
		m_playerBoard.at(i).playerColor->changeOpacity(1.0f);
		m_playerBoard.at(i).playerColor->toggleOutline(true);
	}
}

void ScoreUIState::init()
{
}

void ScoreUIState::update(double dt)
{
	IO::get()->setMouseModeAbsolute();
	m_background->setPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y);

	ServerToClient::ScoreBoardEntry* playerScores = Client::getInstance()->m_scoreBoard;

	if (!checkIfSorted(playerScores, MAX_PLAYERS_LOBBY))
	{
		qsort(playerScores, MAX_PLAYERS_LOBBY, sizeof(ServerToClient::ScoreBoardEntry), playerScoreComparison);
	}

	for (size_t i = 0; i < 8; i++)
	{
		if (playerScores[i].id == Client::getInstance()->m_clientId)
			m_playerBoard.at(i).playerName->changeText(std::wstring_convert<std::codecvt_utf8<wchar_t>>().from_bytes(playerScores[i].playerName));
		else
			m_playerBoard.at(i).playerName->changeText(std::wstring_convert<std::codecvt_utf8<wchar_t>>().from_bytes(playerScores[i].playerName));

		unsigned long temp = (((int)(playerScores[i].color.x * 255) & 0xff) << 16) + (((int)(playerScores[i].color.y * 255) & 0xff) << 8) + ((int)(playerScores[i].color.z * 255) & 0xff);
		m_playerBoard.at(i).bankScore->changeText(std::to_wstring(playerScores[i].bankedScore));
		m_playerBoard.at(i).inventoryScore->changeText(std::to_wstring(playerScores[i].inventoryScore));
		m_playerBoard.at(i).playerColor->changeColor(temp);
	}

	if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadPressed(GP::B))
	{
		Client::getInstance()->m_gameOver = false;
		pop_one(false);
	}
}

void ScoreUIState::draw()
{
}

void ScoreUIState::drawUI()
{
	Graphics::getInstance()->get2DRenderTarget()->BeginDraw();
	m_background->render();

	m_backButton->render();
	m_title->render();

	m_nameText->render();
	m_bankText->render();
	m_inventoryText->render();

	for (size_t i = 0; i < m_playerBoard.size(); i++)
	{
		if (m_playerBoard.at(i).playerName->getText() != L"")
		{
			m_playerBoard.at(i).playerName->render();
			m_playerBoard.at(i).bankScore->render();
			m_playerBoard.at(i).inventoryScore->render();
			m_playerBoard.at(i).playerColor->render();
		}
	}

	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
	{
		m_mouse.render();
	}
	Graphics::getInstance()->get2DRenderTarget()->EndDraw();
}

void ScoreUIState::play()
{
	Client::getInstance()->m_gameOver = false;
	AudioController::getInstance()->flush();

	m_background = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"mine.png");
}

void ScoreUIState::pause()
{
	m_background.reset();
}

void ScoreUIState::restart()
{
}
