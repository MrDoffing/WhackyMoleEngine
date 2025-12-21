#include "pch.h"
#include "UIChallengeMode_Leaderboard.h"
#include "Network.h"
#include "ScrollableContentList.h"
#include "Localization.h"
#include "UIShape.h"

void UIChallengeMode_Leaderboard::setupEntries(const std::vector<LeaderboardEntry>& entries)
{
	m_ui_list->clearItems();

	UIRect rect = m_ui_list->getUIPosition().getRect();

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
	if (entries.size() > 0)
		m_ui_list->setContentHeight(itemHeight * entries.size() + itemSpacing * (entries.size() - 1) + edgePadding * 2);
	else
		m_ui_list->setContentHeight(0);
}

void UIChallengeMode_Leaderboard::clearEntries()
{
	m_ui_list->clearItems();
}

void UIChallengeMode_Leaderboard::updateInteraction(float dt)
{
	m_ui_list->updateInteraction(dt);

	LeaderboardManager& leaderboardMan = Network::getInstance()->getLeaderboardManager();
	I_Leaderboard& leaderboard = leaderboardMan.get(m_leaderboadHandle);
	if (m_leaderboadHandle == 0) {
		// Fetch leaderboard entries from server
		m_leaderboadHandle = leaderboardMan.findLeaderboard("Mineral Collection Time Trial");
	}
	else if (leaderboard.isFound()) {
		const int nrOfEntries = 11;
		if (m_queryStateForEntries == QueryState::Request) {
			m_queryStateForEntries = QueryState::Waiting;
			// request entries
			switch (m_listFilter)
			{
			case UIChallengeMode_Leaderboard::Friends:
				leaderboard.downloadLeaderboardEntries_friends();
				break;
			case UIChallengeMode_Leaderboard::Global:
				leaderboard.downloadLeaderboardEntries_global(1, nrOfEntries);
				break;
			case UIChallengeMode_Leaderboard::GlobalAroundUser:
				leaderboard.downloadLeaderboardEntries_globalAroundUser(-(nrOfEntries - 1) / 2, (nrOfEntries - 1) / 2);
				break;
			}
		}
		if (m_queryStateForEntries == QueryState::Waiting && !leaderboard.isWaitingForEntries()) {
			m_queryStateForEntries = QueryState::Done;
			// get entries
			std::vector<LeaderboardEntry> entries = leaderboard.getEntries();
			if (entries.size() > nrOfEntries)
				entries.resize(nrOfEntries); // limit entries
			setupEntries(entries);
		}
	}
}

void UIChallengeMode_Leaderboard::setListFilter(ListFilter filter)
{
	if (m_listFilter != filter) {
		m_listFilter = filter;
		m_queryStateForEntries = QueryState::Request;
		clearEntries();
	}
}

UIChallengeMode_Leaderboard::ListFilter UIChallengeMode_Leaderboard::getListFilter() const
{
	return m_listFilter;
}

void UIChallengeMode_Leaderboard::refetchLeaderboard()
{
	if (m_queryStateForEntries == QueryState::Done) {
		m_queryStateForEntries = QueryState::Request;
		clearEntries();
	}
}

UIChallengeMode_Leaderboard::UIChallengeMode_Leaderboard(UIPosition position)
{
	setUIPosition(position);

	m_group = std::make_shared<UIGroup>();
	UIComponent::addChild(m_group);

	UIRect rect = UIComponent::getUIPosition().getRect();

	{ // Background
		std::shared_ptr<UIRectangle> background = std::make_shared<UIRectangle>(rect);
		background->setSolidFillColor(UIPalette::GameUI::SectionBackground);
		m_group->addChild(background);
	}
	{ // Content List
		std::shared_ptr<ScrollableContentList> list = std::make_shared<ScrollableContentList>(UIPosition(rect.inset(0.f, 35.f, 0.f, 0.f)));
		list->setContentHeight(0.f);
		m_group->addChild(list);
		m_ui_list = list;
	}
	const float outlineSize = 4.f;
	{ // top ribbon
		const float ribbonSize = 15.f;
		const std::vector<float2> vecShape = {
			rect.edge(HorAlign::Left, VerAlign::Top) + float2(-outlineSize, 0),
			rect.edge(HorAlign::Left, VerAlign::Top) + float2(-outlineSize + ribbonSize, -ribbonSize),
			rect.edge(HorAlign::Right, VerAlign::Top) + float2(outlineSize - ribbonSize, -ribbonSize),
			rect.edge(HorAlign::Right, VerAlign::Top) + float2(outlineSize, 0),
		};
		std::shared_ptr<UIShape> shape = std::make_shared<UIShape>();
		Color ribbonDefault = m_backgroundOutlineColor;
		Color ribbonDark = Color(m_backgroundOutlineColor.getRGB() * 0.5f, m_backgroundOutlineColor.getOpacity());
		shape->getFillBrush().createLinearGradient(vecShape[1], vecShape[2], {
				{0.0f, D2D1::ColorF(ribbonDefault.m_color, ribbonDefault.m_opacity) },
				{0.5f, D2D1::ColorF(ribbonDark.m_color, ribbonDark.m_opacity) },
				{1.0f, D2D1::ColorF(ribbonDefault.m_color, ribbonDefault.m_opacity) }
			});
		shape->createShape(vecShape);
		m_group->addChild(shape);
	}
	{ // bottom ribbon
		const float ribbonSize = 15.f;
		const std::vector<float2> vecShape = {
			rect.edge(HorAlign::Left, VerAlign::Bottom) + float2(-outlineSize + ribbonSize, ribbonSize),
			rect.edge(HorAlign::Left, VerAlign::Bottom) + float2(-outlineSize, 0),
			rect.edge(HorAlign::Right, VerAlign::Bottom) + float2(outlineSize, 0),
			rect.edge(HorAlign::Right, VerAlign::Bottom) + float2(outlineSize - ribbonSize, ribbonSize),
		};
		std::shared_ptr<UIShape> shape = std::make_shared<UIShape>();
		Color ribbonDefault = m_backgroundOutlineColor;
		Color ribbonDark = Color(m_backgroundOutlineColor.getRGB() * 0.5f, m_backgroundOutlineColor.getOpacity());
		shape->getFillBrush().createLinearGradient(vecShape[1], vecShape[2], {
				{0.0f, D2D1::ColorF(ribbonDefault.m_color, ribbonDefault.m_opacity) },
				{0.5f, D2D1::ColorF(ribbonDark.m_color, ribbonDark.m_opacity) },
				{1.0f, D2D1::ColorF(ribbonDefault.m_color, ribbonDefault.m_opacity) }
			});
		shape->createShape(vecShape);
		m_group->addChild(shape);
	}
	{ // ribbon header background
		const float ribbonHeight = 35.f;
		const float ribbonWidth = rect.width() * 0.6f;
		const std::vector<float2> vecShape = {
			rect.edge(HorAlign::Center, VerAlign::Top) + float2(-ribbonWidth / 2, 0),
			rect.edge(HorAlign::Center, VerAlign::Top) + float2(-ribbonWidth / 2 + ribbonHeight, -ribbonHeight),
			rect.edge(HorAlign::Center, VerAlign::Top) + float2(ribbonWidth / 2 - ribbonHeight, -ribbonHeight),
			rect.edge(HorAlign::Center, VerAlign::Top) + float2(ribbonWidth / 2, 0),
		};
		std::shared_ptr<UIShape> shape = std::make_shared<UIShape>();
		shape->setSolidFillColor(m_backgroundOutlineColor);
		shape->createShape(vecShape);
		m_group->addChild(shape);
		{ // Header
			std::shared_ptr<Text> text = std::make_shared<Text>(
				UIPosition(float2(), float2(ribbonWidth, ribbonHeight), HorAlign::Center, VerAlign::Bottom),
				UITextFormats::CreateFormat(UIFonts::GameUI::General(), 30.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
				Localization::getInstance().getWString(L"ui.challenge_mode.leaderboard_header"));
			text->setSkew(-10.f, 0.f);
			text->setTranslation(rect.edge(HorAlign::Center, VerAlign::Top));
			m_group->addChild(text);
		}
	}
	{ // ribbon footer background
		const float ribbonHeight = 35.f;
		const float ribbonWidth = rect.width() * 0.85f;
		const std::vector<float2> vecShape = {
			rect.edge(HorAlign::Center, VerAlign::Bottom) + float2(-ribbonWidth / 2 + ribbonHeight, ribbonHeight),
			rect.edge(HorAlign::Center, VerAlign::Bottom) + float2(-ribbonWidth / 2, 0),
			rect.edge(HorAlign::Center, VerAlign::Bottom) + float2(ribbonWidth / 2, 0),
			rect.edge(HorAlign::Center, VerAlign::Bottom) + float2(ribbonWidth / 2 - ribbonHeight, ribbonHeight),
		};
		std::shared_ptr<UIShape> shape = std::make_shared<UIShape>();
		shape->setSolidFillColor(m_backgroundOutlineColor);
		shape->createShape(vecShape);
		m_group->addChild(shape);
	}
	{ // left outline
		UIRect bb = UIRect(rect.edge(HorAlign::Left, VerAlign::Top), float2(outlineSize, rect.height()), HorAlign::Right, VerAlign::Top);
		std::shared_ptr<UIRectangle> background = std::make_shared<UIRectangle>(bb);
		background->setSolidFillColor(m_backgroundOutlineColor);
		m_group->addChild(background);
	}
	{ // right outline
		UIRect bb = UIRect(rect.edge(HorAlign::Right, VerAlign::Top), float2(outlineSize, rect.height()), HorAlign::Left, VerAlign::Top);
		std::shared_ptr<UIRectangle> background = std::make_shared<UIRectangle>(bb);
		background->setSolidFillColor(m_backgroundOutlineColor);
		m_group->addChild(background);
	}

	const float itemSpacing = 10.f;
	const float edgePadding = 10.f;
	const float colPosWidth = 80.f;
	const float colScoreWidth = 100.f;
	const float colNameWidth = rect.width() - colPosWidth - colScoreWidth - edgePadding * 2 - itemSpacing * 2;

	{ // Header - Rank
		std::shared_ptr<Text> text = std::make_shared<Text>(
			UIPosition(float2(), float2(colPosWidth, 30.f), HorAlign::Left, VerAlign::Top),
			UITextFormats::CreateFormat(UIFonts::GameUI::General(), 30.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			Localization::getInstance().getWString(L"ui.challenge_mode.leaderboard_rank"));
		text->setTranslation(rect.edge(HorAlign::Left, VerAlign::Top) + float2(edgePadding, 5.f));
		text->setSkew(-10.f, 0.f);
		m_group->addChild(text);
	}
	{ // Header - Name
		std::shared_ptr<Text> text = std::make_shared<Text>(
			UIPosition(float2(), float2(colNameWidth, 30.f), HorAlign::Left, VerAlign::Top),
			UITextFormats::CreateFormat(UIFonts::GameUI::General(), 30.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			Localization::getInstance().getWString(L"ui.challenge_mode.leaderboard_user"));
		text->setTranslation(rect.edge(HorAlign::Left, VerAlign::Top) + float2(edgePadding + colPosWidth + itemSpacing, 5.f));
		text->setSkew(-10.f, 0.f);
		m_group->addChild(text);
	}
	{ // Header - Score
		std::shared_ptr<Text> text = std::make_shared<Text>(
			UIPosition(float2(), float2(colScoreWidth, 30.f), HorAlign::Right, VerAlign::Top),
			UITextFormats::CreateFormat(UIFonts::GameUI::General(), 30.f, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			Localization::getInstance().getWString(L"ui.challenge_mode.leaderboard_score"));
		text->setTranslation(rect.edge(HorAlign::Right, VerAlign::Top) + float2(-edgePadding, 5.f));
		text->setSkew(-10.f, 0.f);
		m_group->addChild(text);
	}

}
