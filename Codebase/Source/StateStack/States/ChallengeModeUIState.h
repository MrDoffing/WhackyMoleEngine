#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "CommonMenuFoundation.h"
#include "GamePadHandler.h"
#include "Controls.h"
#include "GroupMatchmakingWidget.h"
#include "UILeaderboard.h"

class ChallengeModeUIState : public StateItem, public CommonMenuFoundation
{
private:
	// Menu Foundation
	std::shared_ptr<Text> m_title;
	std::shared_ptr<GroupMatchmakingWidget> m_groupMatchmakingWidget;

	// Menu
	std::shared_ptr<UIGroup> m_group;

	// UI
	std::shared_ptr<UIButton> m_filterButton_friends;
	std::shared_ptr<UIButton> m_filterButton_global;
	std::shared_ptr<UIButton> m_filterButton_local;
	std::shared_ptr<UIButton> m_startButton;
	std::shared_ptr<UILeaderboard> m_leaderboardWidget;

public:
	ChallengeModeUIState();

	void init() override;
	void destruct() override;
	void update(float dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};