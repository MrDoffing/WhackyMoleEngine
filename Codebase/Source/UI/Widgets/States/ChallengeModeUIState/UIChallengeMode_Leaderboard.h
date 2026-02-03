#pragma once
#include "UIComponent.h"
#include "UIGroup.h"
#include "Text.h"
#include "LeaderboardManager.h"
#include "Leaderboards.h"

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
	std::shared_ptr<ScrollableContentList> m_ui_list;

	enum class QueryState {
		Request,
		Waiting,
		Done
	};
	QueryState m_queryStateForEntries = QueryState::Request;
	LeaderboardHandle m_leaderboadHandle = 0;
	ListFilter m_listFilter = ListFilter::GlobalAroundUser;
	std::string m_leaderboardIdentifier = LeaderboardCollectionTimeTrial::Identifier;

	// UI settings
	const Color m_blockBackgroundColor = Color(0x2E222F, 1.0f);
	const Color m_generalTextColor = Color(0x7F708A, 1.0f);
	const Color m_hightlightTextColor = Color(0xFFFFFF, 1.0f);

	const Color m_backgroundOutlineColor = Color(0x3D3445, 1.0f);

	bool m_showTools = false;

	std::vector<std::pair<std::shared_ptr<Text>, std::wstring>> m_localizedTextComponents;

private:
	void draw(const D2D1::Matrix3x2F& transform) override {};

	void setupEntries(const std::vector<LeaderboardEntry>& entries);
	void clearEntries();

	static std::wstring getToolSvgName(ExplosionToolType tool);
	static std::wstring getToolSvgName(MovementToolType tool);
	static std::wstring getToolSvgName(MeleeToolType tool);

public:

	void updateInteraction(float dt);

	void setListFilter(ListFilter filter);
	ListFilter getListFilter() const;
	void refetchLeaderboard();

	void applyLocalization();

	UIChallengeMode_Leaderboard(UIPosition position = UIPosition(), bool showTools = true);

};