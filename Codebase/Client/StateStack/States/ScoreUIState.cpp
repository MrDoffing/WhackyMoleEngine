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
	m_teamScoreBoardFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_teamPlacementFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 80.0f);

	std::shared_ptr<TextFormat> buttonFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 50.0f);
	titleTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonFormat, L"BACK", 10.0f);
	m_title = std::make_shared<Text>(GridPosition(GRID_X::X1, GRID_Y::Y1, 300.0f, 50.0f, GRID_POSITION_TYPE::TOP_LEFT), titleTextFormat, L"SCORE BOARD");

	m_nameText = std::make_shared<Text>(GridPosition((GRID_X)m_nameGridOffset, GRID_Y::Y1, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"NAME");
	m_bankText = std::make_shared<Text>(GridPosition((GRID_X)m_scoreGridOffset, GRID_Y::Y1, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"SCORE");
	m_inventoryText = std::make_shared<Text>(GridPosition((GRID_X)m_inventoryGridOffset, GRID_Y::Y1, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonFormat, L"INVENTORY");

	m_trophy = std::make_shared<Image>(GridPosition(), L"trophy.png");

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
		m_playerBoard.at(i).playerColor->setOutlineRender(true);
	}
}

void ScoreUIState::init()
{
}

void ScoreUIState::update(double dt)
{
	IO::get()->setMouseModeAbsolute();

	float x = (float)Graphics::getInstance()->getClientSize().x;
	float y = (float)Graphics::getInstance()->getClientSize().y;
	if (x * 9.0f / 16.0f > y)
		y = x * 9.0f / 16.0f;
	else
		x = y * 16.0f / 9.0f;
	m_background->setAbsolutePosition(0.0f, x, 0.0f, y);

	ServerToClient::ScoreBoardEntry* playerScores = Client::getInstance()->m_scoreBoard;

	//Have we received new score board data?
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

		//Are we playing in teams or FFA?
		if (Client::getInstance()->m_teams)
		{
			m_teamBanner.clear();

			int nrOfTeams = 0;
			std::vector<teamScoreData> teams;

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
						teams.at(teamIndex).Inventoryscore += m_scoreBoardEntries[playerIndex].inventoryScore;
						teams.at(teamIndex).playersInTeam++;
						teamFound = true;
						break;
					}
				}
				if (!teamFound)
				{
					nrOfTeams++;
					teams.push_back(teamScoreData());
					teams.back().score = m_scoreBoardEntries[playerIndex].bankedScore;
					teams.back().Inventoryscore = m_scoreBoardEntries[playerIndex].inventoryScore;
					teams.back().teamColour = tempColour;
					teams.back().playersInTeam = 1;

					m_teamBanner.push_back(teamBanner(m_teamScoreBoardFormat, m_teamPlacementFormat));
					m_teamBanner.back().teamBackground->setColor(tempColour);
				}
			}

			//Some offsets and widths

			DirectX::XMINT2 screensize = Graphics::getInstance()->getClientSize();

			unsigned int baseoffsetx = (screensize.x / 2) - 340;
			unsigned int colourWidth = 20;
			unsigned int nameWidth = 300;
			unsigned int bankWidth = 150;
			unsigned int inventoryWidth = 150;

			unsigned int baseoffsety = ((screensize.y - 720) / 2) + 100;



			//What placement does each team have?
			for (size_t teamIndex = 0; teamIndex < teams.size(); teamIndex++)
			{
				for (size_t teamIndexOther = 0; teamIndexOther < teams.size(); teamIndexOther++)
				{
					if (teams.at(teamIndex).score < teams.at(teamIndexOther).score)
					{
						teams.at(teamIndex).teamPlacement++;
					}
					else if (teams.at(teamIndex).score == teams.at(teamIndexOther).score) //Inventory score tie breaker
					{
						if (teams.at(teamIndex).Inventoryscore < teams.at(teamIndexOther).Inventoryscore)
						{
							teams.at(teamIndex).teamPlacement++;
						}
						else if (teams.at(teamIndex).Inventoryscore == teams.at(teamIndexOther).Inventoryscore)
						{
							if (teams.at(teamIndex).teamColour < teams.at(teamIndexOther).teamColour) //Weird tie breaker, thanks Simon
							{
								teams.at(teamIndex).teamPlacement++;
							}
						}
					}
				}
			}
			for (size_t teamIndex = 0; teamIndex < teams.size(); teamIndex++)
			{
				unsigned int tempOffsetx = baseoffsetx;
				unsigned int tempOffsety = (baseoffsety + (teams.at(teamIndex).teamPlacement * 50));

				//Displace based on the number of players in teams above
				for (size_t i = 0; i < teams.at(teamIndex).teamPlacement; i++)
				{
					//Find the team with placement i
					int placementIndex = -1;
					for (int teamPlacementIndex = 0; teamPlacementIndex < nrOfTeams; teamPlacementIndex++)
					{
						if (teams.at(teamPlacementIndex).teamPlacement == i)
						{
							placementIndex = teamPlacementIndex;
							break;
						}
					}
					if (placementIndex != -1)
					{
						tempOffsety += (teams.at(placementIndex).playersInTeam * 50);
					}
				}

				m_teamBanner.at(teamIndex).teamText->setGridPosition(GridPosition(float(tempOffsetx), float(tempOffsetx + 300), float(tempOffsety + 10), float(tempOffsety + 50)));
				m_teamBanner.at(teamIndex).teamBackground->setGridPosition(GridPosition(float(tempOffsetx), float(tempOffsetx + 300), float(tempOffsety), float(tempOffsety + 50)));

				m_teamBanner.at(teamIndex).teamText->setText(L"Team score: " + std::to_wstring(teams.at(teamIndex).score));
			}

			unsigned int bankOffset = 225;
			unsigned int invOffset = 380;


			m_nameText->setGridPosition(GridPosition(float(baseoffsetx + colourWidth), float(baseoffsetx + colourWidth + nameWidth), float(baseoffsety - 50), float(baseoffsety)));
			m_bankText->setGridPosition(GridPosition(float(baseoffsetx + colourWidth + bankOffset), float(baseoffsetx + colourWidth + nameWidth + bankOffset), float(baseoffsety - 50), float(baseoffsety)));
			m_inventoryText->setGridPosition(GridPosition(float(baseoffsetx + colourWidth + invOffset), float(baseoffsetx + colourWidth + nameWidth + invOffset), float(baseoffsety - 50), float(baseoffsety)));
			m_trophy->setGridPosition(GridPosition(float(baseoffsetx - 55), float(baseoffsetx - 5), float(baseoffsety), float(baseoffsety + 50)));

			//For each player, find out which team it belongs to, we know they come in sorted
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

				//Place the player in the score board with MATH!
				if (teamNumber != -1)
				{
					unsigned int tempOffsetx = baseoffsetx;
					unsigned int tempOffsety = (baseoffsety + (teams.at(teamNumber).teamPlacement * 50) + ((teams.at(teamNumber).playerCount + 1) * 50) + 10);

					//Displace based on the number of players in teams above
					for (size_t i = 0; i < teams.at(teamNumber).teamPlacement; i++)
					{
						//Find the team with placement i
						int placementIndex = -1;
						for (int teamPlacementIndex = 0; teamPlacementIndex < nrOfTeams; teamPlacementIndex++)
						{
							if (teams.at(teamPlacementIndex).teamPlacement == i)
							{
								placementIndex = teamPlacementIndex;
								break;
							}
						}
						if (placementIndex != -1)
						{
							tempOffsety += (teams.at(placementIndex).playersInTeam * 50);
						}
					}

					m_playerBoard.at(playerIndex).playerColor->setGridPosition(GridPosition(float(tempOffsetx), float(tempOffsetx + colourWidth), float(tempOffsety + 5), float(tempOffsety + colourWidth + 5)));
					m_playerBoard.at(playerIndex).playerName->setGridPosition(GridPosition(float(tempOffsetx + colourWidth), float(tempOffsetx + colourWidth + nameWidth), float(tempOffsety), float(tempOffsety + 50)));
					m_playerBoard.at(playerIndex).bankScore->setGridPosition(GridPosition(float(tempOffsetx + colourWidth + nameWidth), float(tempOffsetx + colourWidth + nameWidth + bankWidth), float(tempOffsety), float(tempOffsety + 50)));
					m_playerBoard.at(playerIndex).inventoryScore->setGridPosition(GridPosition(float(tempOffsetx + colourWidth + nameWidth + bankWidth), float(tempOffsetx + colourWidth + nameWidth + bankWidth + inventoryWidth), float(tempOffsety), float(tempOffsety + 50)));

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
			m_nameText->setGridPosition(GridPosition((GRID_X)m_nameGridOffset, GRID_Y::Y4, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER));
			m_bankText->setGridPosition(GridPosition((GRID_X)m_scoreGridOffset, GRID_Y::Y4, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER));
			m_inventoryText->setGridPosition(GridPosition((GRID_X)m_inventoryGridOffset, GRID_Y::Y4, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER));

			for (size_t i = 0; i < MAX_PLAYERS_LOBBY; i++)
			{
				int offset = 7 + (2 * (int)i);

				if (i == 0)
				{
					unsigned int nameOffset = unsigned int(m_scoreBoardEntries[i].playerName.size() / 2) + 2;
					m_trophy->setGridPosition(GridPosition((GRID_X)(m_nameGridOffset - nameOffset), (GRID_Y)(offset - 1), 50.0f, 50.0f, GRID_POSITION_TYPE::CENTER));
				}

				m_playerBoard.at(i).playerName->setGridPosition(GridPosition((GRID_X)m_nameGridOffset, (GRID_Y)offset, 300.0f, 50.0f, GRID_POSITION_TYPE::CENTER));
				m_playerBoard.at(i).playerName->setText(std::wstring_convert<std::codecvt_utf8<wchar_t>>().from_bytes(m_scoreBoardEntries[i].playerName));

				m_playerBoard.at(i).bankScore->setGridPosition(GridPosition((GRID_X)m_scoreGridOffset, (GRID_Y)offset, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER));
				m_playerBoard.at(i).bankScore->setText(std::to_wstring(m_scoreBoardEntries[i].bankedScore));

				m_playerBoard.at(i).inventoryScore->setGridPosition(GridPosition((GRID_X)m_inventoryGridOffset, (GRID_Y)offset, 150.f, 50.0f, GRID_POSITION_TYPE::CENTER));
				m_playerBoard.at(i).inventoryScore->setText(std::to_wstring(m_scoreBoardEntries[i].inventoryScore));

				unsigned long temp = (((int)(m_scoreBoardEntries[i].color.x * 255) & 0xff) << 16) + (((int)(m_scoreBoardEntries[i].color.y * 255) & 0xff) << 8) + ((int)(m_scoreBoardEntries[i].color.z * 255) & 0xff);
				m_playerBoard.at(i).playerColor->setGridPosition(GridPosition((GRID_X)m_colorGridOffset, (GRID_Y)offset, 20.0f, 20.0f, GRID_POSITION_TYPE::CENTER));
				m_playerBoard.at(i).playerColor->setColor(temp);
			}

		}

		for (size_t i = 0; i < MAX_PLAYERS_LOBBY; i++)
		{
			m_scoreBoardEntries[i] = playerScores[i];
		}
	}

	if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadPressed(GamePadButton::B))
	{
		//Client::getInstance()->m_gameOver = false;
		Client::getInstance()->m_gameState = ClientGameState::lobby;
		pop_one(false);
	}
}

void ScoreUIState::draw()
{
}

void ScoreUIState::drawUI()
{
	Graphics2D::BeginDraw();

	m_background->render();

	m_backButton->render();
	m_title->render();

	if (Client::getInstance()->m_teams)
	{
		for (size_t i = 0; i < m_teamBanner.size(); i++)
		{
			m_teamBanner.at(i).teamBackground->render();
			m_teamBanner.at(i).teamText->render();
		}
	}

	m_nameText->render();
	m_bankText->render();
	m_inventoryText->render();
	m_trophy->render();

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

	Graphics2D::EndDraw();
}

void ScoreUIState::play()
{
	//Client::getInstance()->m_gameOver = false;

	m_background = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"mine.png");
}

void ScoreUIState::pause()
{
	m_background.reset();
}

void ScoreUIState::restart()
{
}
