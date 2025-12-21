#pragma once
#include "UIComponent.h"
#include "UIGroup.h"
#include "Text.h"
#include "LeaderboardManager.h"

#include "ScrollableContentList.h"

class UIChallengeMode_Leaderboard : public UIComponent
{
public:
	enum ListFilter {
		Friends,
		Global,
		GlobalAroundUser
	};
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
	ListFilter m_listFilter = ListFilter::GlobalAroundUser;

	// UI settings
	const Color m_blockBackgroundColor = Color(0x2E222F, 1.0f);
	const Color m_generalTextColor = Color(0x7F708A, 1.0f);
	const Color m_hightlightTextColor = Color(0xFFFFFF, 1.0f);

	const Color m_backgroundOutlineColor = Color(0x3D3445, 1.0f);

private:
	void draw(const D2D1::Matrix3x2F& transform) override {};

	void setupEntries(const std::vector<LeaderboardEntry>& entries);
	void clearEntries();

public:

	void updateInteraction(float dt);

	void setListFilter(ListFilter filter);
	ListFilter getListFilter() const;
	void refetchLeaderboard();


	UIChallengeMode_Leaderboard(UIPosition position = UIPosition());

};