#include "pch.h"
#include "UILeaderboard.h"
#include "Network.h"
#include "ScrollableContentList.h"

void UILeaderboard::setupEntries(const std::vector<LeaderboardEntry>& entries)
{
	m_ui_list->clearItems();

	UIRect rect = UIComponent::getUIPosition().getRect();

	const float itemHeight = 40.f;
	const float itemSpacing = 10.f;
	for (size_t i = 0; i < entries.size(); i++) {
		const LeaderboardEntry& entry = entries[i];
		std::string text = "[" + std::to_string(entry.m_globalRank) + "] " + entry.m_name + ": " + std::to_string(entry.m_score);
		std::shared_ptr<Text> entryText = std::make_shared<Text>(
			UIPosition(rect.edge(HorAlign::Left, VerAlign::Top) + float2(0, (itemHeight + itemSpacing) * i), float2(rect.width(), 40), HorAlign::Left, VerAlign::Top),
			UITextFormats::GetFormat(UITextFormats::Formats::ListText),
			str2wstr(text));
		m_ui_list->addItem(entryText);
		m_leaderboardEntries.push_back(LeaderboardEntryUI{ /* TODO */ });
	}
	m_ui_list->setContentHeight(itemHeight * entries.size() + itemSpacing * (entries.size() - 1));
}

void UILeaderboard::updateInteraction(float dt)
{
	m_ui_list->updateInteraction(dt);

	LeaderboardManager& leaderboardMan = Network::getInstance()->getLeaderboardManager();
	I_Leaderboard& leaderboard = leaderboardMan.get(m_leaderboadHandle);
	if (m_leaderboadHandle == 0) {
		// Fetch leaderboard entries from server
		m_leaderboadHandle = leaderboardMan.findLeaderboard("Mineral Collection Time Trial");
	}
	else if (leaderboard.isFound()) {
		if (m_queryStateForEntries == QueryState::Request) {
			m_queryStateForEntries = QueryState::Waiting;
			// request entries
			leaderboard.downloadLeaderboardEntries_global(0, 20);
		}
		if (m_queryStateForEntries == QueryState::Waiting && !leaderboard.isWaitingForEntries()) {
			m_queryStateForEntries = QueryState::Done;
			// get entries
			const std::vector<LeaderboardEntry>& entries = leaderboard.getEntries();
			setupEntries(entries);
		}
	}
}

UILeaderboard::UILeaderboard(UIPosition position)
{
	setUIPosition(position);

	m_group = std::make_shared<UIGroup>();
	UIComponent::addChild(m_group);

	UIRect rect = UIComponent::getUIPosition().getRect();

	{ // Background
		std::shared_ptr<UIRectangle> background = std::make_shared<UIRectangle>(rect);
		background->setSolidFillColor(UIPalette::GameUI::SectionBackground);
		background->setSolidOutline(UIPalette::DarkPurple, 5.f);
		m_group->addChild(background);
	}
	{ // Content List
		std::shared_ptr<ScrollableContentList> list = std::make_shared<ScrollableContentList>(UIPosition(rect));
		list->setContentHeight(0.f);
		m_group->addChild(list);
		m_ui_list = list;
	}

}
