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
	titleTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonFormat, L"BACK", 10.0f);
	m_title = std::make_shared<Text>(GridPosition(GRID_X::X10, GRID_Y::Y1, 300.0f, 50.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"SCORE BOARD");

	m_nameText = std::make_shared<Text>(GridPosition((GRID_X)m_nameGridOffset, GRID_Y::Y5, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"NAME");
	m_bankText = std::make_shared<Text>(GridPosition((GRID_X)m_scoreGridOffset, GRID_Y::Y5, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"SCORE");
	m_inventoryText = std::make_shared<Text>(GridPosition((GRID_X)m_inventoryGridOffset, GRID_Y::Y5, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"INVENTORY");

	m_playerBoard.reserve(MAX_PLAYERS_LOBBY);
	for (size_t i = 0; i < MAX_PLAYERS_LOBBY; i++)
	{
		int offset = 7 + (2 * (int)i);
		m_playerBoard.push_back(ScoreBoard());
		m_playerBoard.at(i).playerColor = std::make_unique<PlainSquare>(GridPosition((GRID_X)m_colorGridOffset, (GRID_Y)offset, 20.0f, 20.0f, GRID_POSITION_TYPE::CENTER));
		m_playerBoard.at(i).playerName = std::make_shared<Text>(GridPosition((GRID_X)m_nameGridOffset, (GRID_Y)offset, 300.0f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"");
		m_playerBoard.at(i).bankScore = std::make_shared<Text>(GridPosition((GRID_X)m_scoreGridOffset, (GRID_Y)offset, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"");
		m_playerBoard.at(i).inventoryScore = std::make_shared<Text>(GridPosition((GRID_X)m_inventoryGridOffset, (GRID_Y)offset, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"");
		m_playerBoard.at(i).playerColor->setRoundness(5.0f);
		m_playerBoard.at(i).playerColor->setOpacity(1.0f);
		m_playerBoard.at(i).playerColor->toggleOutline(true);
	}
	if (Client::getInstance()->m_teams)
	{

	}
}

void ScoreUIState::init()
{
}

void ScoreUIState::update(double dt)
{
	IO::get()->setMouseModeAbsolute();
	m_background->setAbsolutePosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y);

	ServerToClient::ScoreBoardEntry* playerScores = Client::getInstance()->m_scoreBoard;

	//TESTING PURPOSES REMOVE ME!

	Client::getInstance()->m_teams = true;

	for (size_t i = 0; i < MAX_PLAYERS_LOBBY; i++)
	{
		playerScores[i].id = i + 1;
	}

	playerScores[0].playerName = "One";
	playerScores[0].color = float3(1, 0, 0);
	playerScores[0].bankedScore = 60;
	playerScores[0].inventoryScore = 20;

	playerScores[1].playerName = "Two";
	playerScores[1].color = float3(1, 0, 0);
	playerScores[1].bankedScore = 40;
	playerScores[1].inventoryScore = 10;

	playerScores[2].playerName = "Three";
	playerScores[2].color = float3(0.5, 0.5, 0);
	playerScores[2].bankedScore = 50;
	playerScores[2].inventoryScore = 20;

	playerScores[3].playerName = "Four";
	playerScores[3].color = float3(0.5, 0.5, 0);
	playerScores[3].bankedScore = 3;
	playerScores[3].inventoryScore = 5;

	playerScores[4].playerName = "Five";
	playerScores[4].color = float3(0, 1, 0);
	playerScores[4].bankedScore = 39;
	playerScores[4].inventoryScore = 1;

	playerScores[5].playerName = "Six";
	playerScores[5].color = float3(0, 1, 0);
	playerScores[5].bankedScore = 30;
	playerScores[5].inventoryScore = 0;

	playerScores[6].playerName = "Seven";
	playerScores[6].color = float3(0, 0, 1);
	playerScores[6].bankedScore = 3;
	playerScores[6].inventoryScore = 2;

	playerScores[7].playerName = "Eight";
	playerScores[7].color = float3(0, 0, 1);
	playerScores[7].bankedScore = 1;
	playerScores[7].inventoryScore = 0;


	//HERE ENDS THE TESTING!
	// IF THIS IS IN THE PULL REQUEST; FILIP WILL BUY PIZZA FOR YOU!

	bool different = false;
	for (size_t i = 0; i < MAX_PLAYERS_LOBBY; i++)
	{
		if (m_scoreBoardEntries[i] != playerScores[i]) //THIS WILL NOT WORK, AS WE CHANGE THE LEFT ARRAY EVERY UPDATE!
		{
			different = true;
			break;
		}
	}

	uint8_t nrOfPlayers = 0;
	ServerToClient::ScoreBoardEntry emptyEntry;

	if (different)
	{
		for (size_t i = 0; i < MAX_PLAYERS_LOBBY; i++)
		{
			if (playerScores[i] != emptyEntry)
			{
				m_scoreBoardEntries[i] = playerScores[i];
				nrOfPlayers++;
			}
		}
		qsort(m_scoreBoardEntries, MAX_PLAYERS_LOBBY, sizeof(ServerToClient::ScoreBoardEntry), playerScoreComparison);

		if (Client::getInstance()->m_teams)
		{
			int nrOfTeams = 0;
			std::vector<teamScoreData> teams; //Combine this information to one struct?

			//Lets find out how many teams there are, and what score they have
			for (size_t playerIndex = 0; playerIndex < nrOfPlayers; playerIndex++)
			{
				bool teamFound = false;
				unsigned long tempColour = (((int)(m_scoreBoardEntries[playerIndex].color.x * 255) & 0xff) << 16) + (((int)(m_scoreBoardEntries[playerIndex].color.y * 255) & 0xff) << 8) + ((int)(m_scoreBoardEntries[playerIndex].color.z * 255) & 0xff);
				for (size_t teamIndex = 0; teamIndex < teams.size(); teamIndex++)
				{
					if (tempColour == teams.at(teamIndex).teamColour)
					{
						teams.at(teamIndex).score += m_scoreBoardEntries[playerIndex].bankedScore;
						teamFound = true;
						break;
					}
				}
				if (!teamFound)
				{
					nrOfTeams++;
					teams.push_back(teamScoreData());
					teams.back().score = m_scoreBoardEntries[playerIndex].bankedScore;
					teams.back().teamColour = tempColour;
				}
			}

			//placement
			for (size_t teamIndex = 0; teamIndex < teams.size(); teamIndex++)
			{
				for (size_t teamIndexOther = 0; teamIndexOther < teams.size(); teamIndexOther++)
				{
					if (teams.at(teamIndex).score < teams.at(teamIndexOther).score)
					{
						teams.at(teamIndex).teamPlacement++;
					}
				}
			}

			unsigned int offsetx = 160;
			unsigned int colourWidth = 20;
			unsigned int nameWidth = 200;
			unsigned int bankWidth = 100;
			unsigned int inventoryWidth = 100;

			DirectX::XMINT2 screensize = Graphics::getInstance()->getClientSize();

			unsigned int baseoffsety = screensize.y / 4;
			for (size_t playerIndex = 0; playerIndex < nrOfPlayers; playerIndex++)
			{
				size_t teamNumber = -1;
				unsigned long tempColour = (((int)(m_scoreBoardEntries[playerIndex].color.x * 255) & 0xff) << 16) + (((int)(m_scoreBoardEntries[playerIndex].color.y * 255) & 0xff) << 8) + ((int)(m_scoreBoardEntries[playerIndex].color.z * 255) & 0xff);
				for (size_t teamIndex = 0; teamIndex < nrOfTeams; teamIndex++)
				{
					if (tempColour == teams.at(teamIndex).teamColour)
					{
						teamNumber = teamIndex;
						break;
					}
				}
				if (teamNumber != -1)
				{
					unsigned int tempOffsetx = (float(screensize.x) * float(float(nrOfTeams - 1) / (float)nrOfTeams)) - (nrOfTeams * offsetx) + ((unsigned int)teamNumber * offsetx);
					unsigned int tempOffsety = (baseoffsety + (teams.at(teamNumber).teamPlacement * 100) + (teams.at(teamNumber).playerCount * 50));

					std::cout << "Team " << teamNumber << " height " << tempOffsety << std::endl;


					/*
					m_playerBoard.at(i).playerColor = std::make_unique<PlainSquare>(GridPosition((GRID_X)m_colorGridOffset, (GRID_Y)offset, 20.0f, 20.0f, GRID_POSITION_TYPE::CENTER));
					m_playerBoard.at(i).playerName = std::make_shared<Text>(GridPosition((GRID_X)m_nameGridOffset, (GRID_Y)offset, 300.0f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"");
					m_playerBoard.at(i).bankScore = std::make_shared<Text>(GridPosition((GRID_X)m_scoreGridOffset, (GRID_Y)offset, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"");
					m_playerBoard.at(i).inventoryScore = std::make_shared<Text>(GridPosition((GRID_X)m_inventoryGridOffset, (GRID_Y)offset, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"");
					*/

					m_playerBoard.at(playerIndex).playerColor->setGridPosition(GridPosition(tempOffsetx, tempOffsetx + colourWidth, tempOffsety, tempOffsety + colourWidth));
					m_playerBoard.at(playerIndex).playerName->setGridPosition(GridPosition(tempOffsetx + colourWidth, tempOffsetx + colourWidth + nameWidth, tempOffsety, tempOffsety + 50));
					m_playerBoard.at(playerIndex).bankScore->setGridPosition(GridPosition(tempOffsetx + colourWidth + nameWidth, tempOffsetx + colourWidth + nameWidth + bankWidth, tempOffsety, tempOffsety + 50));
					m_playerBoard.at(playerIndex).inventoryScore->setGridPosition(GridPosition(tempOffsetx + colourWidth + nameWidth + bankWidth, tempOffsetx + colourWidth + nameWidth + bankWidth + inventoryWidth, tempOffsety, tempOffsety + 50));

					m_playerBoard.at(playerIndex).playerName->setText(std::wstring_convert<std::codecvt_utf8<wchar_t>>().from_bytes(m_scoreBoardEntries[playerIndex].playerName));

					m_playerBoard.at(playerIndex).bankScore->setText(std::to_wstring(m_scoreBoardEntries[playerIndex].bankedScore));
					m_playerBoard.at(playerIndex).inventoryScore->setText(std::to_wstring(m_scoreBoardEntries[playerIndex].inventoryScore));

					m_playerBoard.at(playerIndex).playerColor->setColor(tempColour);

					teams.at(teamNumber).playerCount++;
				}
			}

		}
		else
		{
			for (size_t i = 0; i < 8; i++)
			{
				m_playerBoard.at(i).playerName->setText(std::wstring_convert<std::codecvt_utf8<wchar_t>>().from_bytes(playerScores[i].playerName));

				m_playerBoard.at(i).bankScore->setText(std::to_wstring(playerScores[i].bankedScore));
				m_playerBoard.at(i).inventoryScore->setText(std::to_wstring(playerScores[i].inventoryScore));

				unsigned long temp = (((int)(playerScores[i].color.x * 255) & 0xff) << 16) + (((int)(playerScores[i].color.y * 255) & 0xff) << 8) + ((int)(playerScores[i].color.z * 255) & 0xff);
				m_playerBoard.at(i).playerColor->setColor(temp);
			}

		}

		for (size_t i = 0; i < MAX_PLAYERS_LOBBY; i++)
		{
			m_scoreBoardEntries[i] = playerScores[i];
		}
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
	Graphics::getInstance()->get2DdeviceContext()->BeginDraw();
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
	Graphics::getInstance()->get2DdeviceContext()->EndDraw();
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
