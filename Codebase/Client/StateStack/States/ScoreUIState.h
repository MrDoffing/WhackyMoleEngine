#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "Client.h"
#include "CommonMenuFoundation.h"

class ScoreUIState : public StateItem, public CommonMenuFoundation
{
private:
	//ScoreBoard data
	std::array<ServerToClient::ScoreBoardEntry, MAX_PLAYERS_LOBBY> m_scoreBoardEntries;

	struct teamScoreData //Locally generated
	{
		unsigned long teamColour = 0;
		unsigned int score = 0;
		unsigned int Inventoryscore = 0;
		unsigned int teamPlacement = 0;
		unsigned int playersInTeam = 0; //The number of players in the team
		unsigned int playerCount = 0; //This counts the number of players in the team that have been put into the scoreboard
	};

	// Drawables
	std::shared_ptr<Button> m_backButton;
	std::shared_ptr<Text> m_title;

	std::shared_ptr<Text> m_nameText;
	std::shared_ptr<Text> m_bankText;
	std::shared_ptr<Text> m_inventoryText;

	//For teams

	std::shared_ptr<TextFormat> m_teamScoreBoardFormat;
	std::shared_ptr<TextFormat> m_teamPlacementFormat;
	std::shared_ptr<Image> m_trophy;

	struct teamBanner
	{
		std::shared_ptr<Text> teamText;
		std::shared_ptr<PlainSquare> teamBackground;

		teamBanner() {
			teamText = std::make_shared<Text>();
			teamBackground = std::make_shared<PlainSquare>();
		};

		teamBanner(std::shared_ptr<TextFormat> textFormat, std::shared_ptr<TextFormat> placementFormat) {
			teamText = std::make_shared<Text>(GridPosition(), textFormat, L"");
			teamBackground = std::make_shared<PlainSquare>();

			teamBackground->setRoundness(10.f);
		};
	};

	std::vector<teamBanner> m_teamBanner;

	struct ScoreBoard
	{
		std::shared_ptr<PlainSquare> playerColor;
		std::shared_ptr<Text> playerName;
		std::shared_ptr<Text> bankScore;
		std::shared_ptr<Text> inventoryScore;
	};
	std::vector<ScoreBoard> m_playerBoard;

	// offsets for the UI
	int m_colorGridOffset = 21;
	int m_nameGridOffset = 3;
	int m_scoreGridOffset = 11;
	int m_inventoryGridOffset = 17;

	//Helper function to see if scoreBoard is sorted
	bool checkIfSorted(ServerToClient::ScoreBoardEntry*, int numberOfEntries);

public:
	ScoreUIState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};