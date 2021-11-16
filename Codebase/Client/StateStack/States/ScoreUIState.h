#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "Client.h"

class ScoreUIState : public StateItem
{
private:
	// Drawables
	std::shared_ptr<Button> m_backButton;
	std::shared_ptr<Text> m_title;

	std::shared_ptr<Text> m_nameText;
	std::shared_ptr<Text> m_bankText;
	std::shared_ptr<Text> m_inventoryText;
	MouseIcon m_mouse;

	struct ScoreBoard
	{
		std::shared_ptr<PlainSquare> playerColor;
		std::shared_ptr<Text> playerName;
		std::shared_ptr<Text> bankScore;
		std::shared_ptr<Text> inventoryScore;
	};
	std::vector<ScoreBoard> m_playerBoard;

	std::unique_ptr<Image> m_background;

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