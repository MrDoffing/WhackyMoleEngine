#include "pch.h"
#include "UILeaderboard.h"
#include "Network.h"
#include "ScrollableContentList.h"
#include "Localization.h"

void UILeaderboard::setupEntries(const std::vector<LeaderboardEntry>& entries)
{
	m_ui_list->clearItems();

	UIRect rect = UIComponent::getUIPosition().getRect();

	const float itemHeight = 30.f;
	const float itemSpacing = 10.f;
	const float edgePadding = 10.f;
	const float colPosWidth = 80.f;
	const float colScoreWidth = 100.f;
	const float colNameWidth = rect.width() - colPosWidth - colScoreWidth - edgePadding * 2 - itemSpacing * 2;
	for (size_t i = 0; i < entries.size(); i++) {
		const LeaderboardEntry& entry = entries[i];
		const bool isLocalUser = (entry.m_steamIDUser == Network::getInstance()->getSteamId());
		{ // position
			std::string text = std::to_string(entry.m_globalRank);
			std::shared_ptr<Text> entryText = std::make_shared<Text>(
				UIPosition(rect.edge(HorAlign::Left, VerAlign::Top) + float2(edgePadding, edgePadding + (itemHeight + itemSpacing) * i), float2(colPosWidth, itemHeight), HorAlign::Left, VerAlign::Top),
				UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.0f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
				str2wstr(text));
			entryText->setColor(isLocalUser ? m_hightlightTextColor : m_generalTextColor);
			{ // background
				std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(
					UIPosition(entryText->getUIPosition().getRect()));
				shape->setSolidFillColor(m_blockBackgroundColor);
				shape->setRoundness(5.f);
				m_ui_list->addItem(shape);
			}
			m_ui_list->addItem(entryText);
		}
		{ // name
			std::string text = entry.m_name;
			std::shared_ptr<Text> entryText = std::make_shared<Text>(
				UIPosition(rect.edge(HorAlign::Left, VerAlign::Top) + float2(edgePadding + colPosWidth + itemSpacing, edgePadding + (itemHeight + itemSpacing) * i), float2(colNameWidth, itemHeight), HorAlign::Left, VerAlign::Top),
				UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.0f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
				str2wstr(text));
			entryText->setColor(isLocalUser ? m_hightlightTextColor : m_generalTextColor);
			{ // background
				std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(
					UIPosition(entryText->getUIPosition().getRect()));
				shape->setSolidFillColor(m_blockBackgroundColor);
				shape->setRoundness(5.f);
				m_ui_list->addItem(shape);
			}
			m_ui_list->addItem(entryText);
		}
		{ // score
			std::string text = std::to_string(entry.m_score);
			std::shared_ptr<Text> entryText = std::make_shared<Text>(
				UIPosition(rect.edge(HorAlign::Right, VerAlign::Top) + float2(-edgePadding, edgePadding + (itemHeight + itemSpacing) * i), float2(colScoreWidth, itemHeight), HorAlign::Right, VerAlign::Top),
				UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.0f, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
				str2wstr(text));
			entryText->setColor(isLocalUser ? m_hightlightTextColor : m_generalTextColor);
			{ // background
				std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(
					UIPosition(entryText->getUIPosition().getRect()));
				shape->setSolidFillColor(m_blockBackgroundColor);
				shape->setRoundness(5.f);
				m_ui_list->addItem(shape);
			}
			m_ui_list->addItem(entryText);
		}
		m_leaderboardEntries.push_back(LeaderboardEntryUI{ /* TODO */ });
	}
	m_ui_list->setContentHeight(itemHeight * entries.size() + itemSpacing * (entries.size() - 1) + edgePadding * 2);
}

void UILeaderboard::clearEntries()
{
	m_ui_list->clearItems();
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
			const int nrOfEntries = 9;
			switch (m_listFilter)
			{
			case UILeaderboard::Friends:
				leaderboard.downloadLeaderboardEntries_friends();
				break;
			case UILeaderboard::Global:
				leaderboard.downloadLeaderboardEntries_global(1, nrOfEntries);
				break;
			case UILeaderboard::GlobalAroundUser:
				leaderboard.downloadLeaderboardEntries_globalAroundUser(-(nrOfEntries - 1) / 2, (nrOfEntries - 1) / 2);
				break;
			}
		}
		if (m_queryStateForEntries == QueryState::Waiting && !leaderboard.isWaitingForEntries()) {
			m_queryStateForEntries = QueryState::Done;
			// get entries
			const std::vector<LeaderboardEntry>& entries = leaderboard.getEntries();
			setupEntries(entries);
		}
	}
}

void UILeaderboard::setListFilter(ListFilter filter)
{
	m_listFilter = filter;
	m_queryStateForEntries = QueryState::Request;
	clearEntries();
}

UILeaderboard::ListFilter UILeaderboard::getListFilter() const
{
	return m_listFilter;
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
		background->setSolidOutline(m_backgroundOutlineColor, 2.f);
		m_group->addChild(background);
	}
	{ // Content List
		std::shared_ptr<ScrollableContentList> list = std::make_shared<ScrollableContentList>(UIPosition(rect));
		list->setContentHeight(0.f);
		m_group->addChild(list);
		m_ui_list = list;
	}

	const float itemSpacing = 10.f;
	const float edgePadding = 10.f;
	const float colPosWidth = 80.f;
	const float colScoreWidth = 100.f;
	const float colNameWidth = rect.width() - colPosWidth - colScoreWidth - edgePadding * 2 - itemSpacing * 2;

	{ // Header - Rank
		std::shared_ptr<Text> text = std::make_shared<Text>(
			UIPosition(float2(), float2(colPosWidth, 30.f), HorAlign::Left, VerAlign::Bottom),
			UITextFormats::CreateFormat(UIFonts::GameUI::General(), 30.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			Localization::getInstance().getWString(L"ui.challenge_mode.column_rank"));
		text->setTranslation(rect.edge(HorAlign::Left, VerAlign::Top) + float2(edgePadding, -5.f));
		text->setSkew(-10.f, 0.f);
		m_group->addChild(text);
	}
	{ // Header - Name
		std::shared_ptr<Text> text = std::make_shared<Text>(
			UIPosition(float2(), float2(colNameWidth, 30.f), HorAlign::Left, VerAlign::Bottom),
			UITextFormats::CreateFormat(UIFonts::GameUI::General(), 30.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			Localization::getInstance().getWString(L"ui.challenge_mode.column_user"));
		text->setTranslation(rect.edge(HorAlign::Left, VerAlign::Top) + float2(edgePadding + colPosWidth + itemSpacing, -5.f));
		text->setSkew(-10.f, 0.f);
		m_group->addChild(text);
	}
	{ // Header - Score
		std::shared_ptr<Text> text = std::make_shared<Text>(
			UIPosition(float2(), float2(colScoreWidth, 30.f), HorAlign::Right, VerAlign::Bottom),
			UITextFormats::CreateFormat(UIFonts::GameUI::General(), 30.f, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			Localization::getInstance().getWString(L"ui.challenge_mode.column_score"));
		text->setTranslation(rect.edge(HorAlign::Right, VerAlign::Top) + float2(-edgePadding, -5.f));
		text->setSkew(-10.f, 0.f);
		m_group->addChild(text);
	}

}
