#pragma once
#include "UIComponent.h"
#include "UIGroup.h"
#include "Text.h"
#include "LeaderboardManager.h"

#include "ScrollableContentList.h"

class UILeaderboard : public UIComponent
{
private:

	std::shared_ptr<UIGroup> m_group;
	struct LeaderboardEntryUI
	{

	};
	std::vector<LeaderboardEntryUI> m_leaderboardEntries;

	std::shared_ptr<ScrollableContentList> m_ui_list;

	enum class QueryState {
		Request,
		Waiting,
		Done
	};
	QueryState m_queryStateForEntries = QueryState::Request;
	LeaderboardHandle m_leaderboadHandle = 0;

private:
	void draw(const D2D1::Matrix3x2F& transform) override {};

	void setupEntries(const std::vector<LeaderboardEntry>& entries);

public:

	void updateInteraction(float dt);

	UILeaderboard(GridPosition position = GridPosition());

};