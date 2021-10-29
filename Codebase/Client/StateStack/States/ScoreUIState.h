#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"

class ScoreUIState : public StateItem
{
private:
	// Drawables
	std::shared_ptr<Button> m_backButton;
	std::shared_ptr<Text> m_title;

	struct PlayerScores
	{
		Text playerName;
		Text playerScore;
	};
	std::vector<PlayerScores> m_playerBoard;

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