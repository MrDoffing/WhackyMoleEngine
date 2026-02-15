#include "pch.h"
#include "UIChallengeMode_Leaderboard.h"
#include "Network.h"
#include "ScrollableContentList.h"
#include "Localization.h"
#include "UIShape.h"
#include "Leaderboards.h"

void UIChallengeMode_Leaderboard::setupEntries(const std::vector<LeaderboardEntry>& entries)
{
	m_ui_list->clearItems();

	UIRect rect = m_ui_list->getUIPosition().getRect();

	const float itemHeight = 30.f;
	const float itemSpacing = 10.f;
	const float edgePadding = 10.f;
	const float toolIconSize = itemHeight - 3.f / 2;
	const float colRankWidth = 80.f;
	const float colScoreWidth = 100.f;
	const float colToolsWidth = 3 * toolIconSize + 2 * itemSpacing; // icon_sizes + icon_padding
	const float colNameWidth = (rect.width() - edgePadding * 2) - (colRankWidth + colScoreWidth + (m_showTools ? colToolsWidth : 0)) - (itemSpacing * 3);
	for (size_t i = 0; i < entries.size(); i++) {
		const LeaderboardEntry& entry = entries[i];
		const bool isLocalUser = (entry.m_steamIDUser == Network::getInstance()->getSteamId());
		ExplosionToolType entryExplosionToolType = ExplosionToolType(-1);
		MovementToolType entryMovementToolType = MovementToolType(-1);
		MeleeToolType entryMeleeToolType = MeleeToolType(-1);
		ScannerToolType entryScannerToolType = ScannerToolType(-1);
		LeaderboardCollectionTimeTrial::FromScoreDetails(entry.m_scoreDetails, entryMeleeToolType, entryExplosionToolType, entryMovementToolType, entryScannerToolType);
		float columnOffset = 0.f;
		{ // rank
			const UIRect columnRect = UIRect(
				rect.edge(HorAlign::Left, VerAlign::Top) + float2(edgePadding + columnOffset, edgePadding + (itemHeight + itemSpacing) * i),
				float2(colRankWidth, itemHeight),
				HorAlign::Left, VerAlign::Top);
			std::string text = std::to_string(entry.m_globalRank);
			std::shared_ptr<Text> entryText = std::make_shared<Text>(
				columnRect,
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
			columnOffset += columnRect.width() + itemSpacing;
		}
		{ // name
			const UIRect columnRect = UIRect(
				rect.edge(HorAlign::Left, VerAlign::Top) + float2(edgePadding + columnOffset, edgePadding + (itemHeight + itemSpacing) * i),
				float2(colNameWidth, itemHeight),
				HorAlign::Left, VerAlign::Top);
			std::string text = entry.m_name;
			std::shared_ptr<Text> entryText = std::make_shared<Text>(
				columnRect,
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
			columnOffset += columnRect.width() + itemSpacing;
		}
		{ // score
			const UIRect columnRect = UIRect(
				rect.edge(HorAlign::Left, VerAlign::Top) + float2(edgePadding + columnOffset, edgePadding + (itemHeight + itemSpacing) * i),
				float2(colScoreWidth, itemHeight),
				HorAlign::Left, VerAlign::Top);
			std::string text = std::to_string(entry.m_score);
			std::shared_ptr<Text> entryText = std::make_shared<Text>(
				columnRect,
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
			columnOffset += columnRect.width() + itemSpacing;
		}
		if (m_showTools) { // tools
			const UIRect columnRect = UIRect(
				rect.edge(HorAlign::Left, VerAlign::Top) + float2(edgePadding + columnOffset, edgePadding + (itemHeight + itemSpacing) * i),
				float2(colToolsWidth, itemHeight),
				HorAlign::Left, VerAlign::Top);

			{ // explosive icon
				UIRect rect = UIRect(columnRect.edge(HorAlign::Left, VerAlign::Center) + float2((toolIconSize + itemSpacing) * 0, 0.f), float2(toolIconSize), HorAlign::Left, VerAlign::Center);
				{ // background
					std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(UIPosition(rect));
					shape->setSolidOutline(UIPalette::White, 2.5f);
					shape->setSolidFillColor(m_blockBackgroundColor);
					shape->setRoundness(3.f);
					m_ui_list->addItem(shape);
				}
				{ // icon
					std::shared_ptr<SVGLoader> shape = std::make_shared<SVGLoader>(UIPosition(rect.inset(5.f)), getToolSvgName(entryExplosionToolType));
					m_ui_list->addItem(shape);
				}
			}
			{ // movement icon
				UIRect rect = UIRect(columnRect.edge(HorAlign::Left, VerAlign::Center) + float2((toolIconSize + itemSpacing) * 1, 0.f), float2(toolIconSize), HorAlign::Left, VerAlign::Center);
				{ // background
					std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(UIPosition(rect));
					shape->setSolidOutline(UIPalette::White, 3.f);
					shape->setSolidFillColor(m_blockBackgroundColor);
					shape->setRoundness(3.f);
					m_ui_list->addItem(shape);
				}
				{ // icon
					std::shared_ptr<SVGLoader> shape = std::make_shared<SVGLoader>(UIPosition(rect.inset(5.f)), getToolSvgName(entryMovementToolType));
					m_ui_list->addItem(shape);
				}
			}
			{ // melee icon
				UIRect rect = UIRect(columnRect.edge(HorAlign::Left, VerAlign::Center) + float2((toolIconSize + itemSpacing) * 2, 0.f), float2(toolIconSize), HorAlign::Left, VerAlign::Center);
				{ // background
					std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(UIPosition(rect));
					shape->setSolidOutline(UIPalette::White, 2.5f);
					shape->setSolidFillColor(m_blockBackgroundColor);
					shape->setRoundness(3.f);
					m_ui_list->addItem(shape);
				}
				{ // icon
					std::shared_ptr<SVGLoader> shape = std::make_shared<SVGLoader>(UIPosition(rect.inset(5.f)), getToolSvgName(entryMeleeToolType));
					m_ui_list->addItem(shape);
				}
			}

			columnOffset += columnRect.width() + itemSpacing;
		}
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

std::wstring UIChallengeMode_Leaderboard::getToolSvgName(ExplosionToolType tool)
{
	switch (tool)
	{
	case ExplosionToolType::Dynamite:
		return L"loadout_Explosion_Dynamite_Small.svg";
	case ExplosionToolType::DetonableSticky:
		return L"loadout_Explosion_DetonableSticky_Small.svg";
	case ExplosionToolType::RocketLauncher:
		return L"loadout_Explosion_RocketLauncher_Small.svg";
	case ExplosionToolType::MagneticBomb:
		return L"loadout_Explosion_MagneticBomb_Small.svg";
	default:
		return L"";
	}
}

std::wstring UIChallengeMode_Leaderboard::getToolSvgName(MovementToolType tool)
{
	switch (tool)
	{
	case MovementToolType::Grapple:
		return L"loadout_Movement_Grapple_Small.svg";
	case MovementToolType::Jetpack:
		return L"loadout_Movement_Jetpack_Small.svg";
	case MovementToolType::RocketJump:
		return L"loadout_Movement_RocketJump_Small.svg";
	default:
		return L"";
	}
}

std::wstring UIChallengeMode_Leaderboard::getToolSvgName(MeleeToolType tool)
{
	switch (tool)
	{
	case MeleeToolType::Pickaxe:
		return L"loadout_Melee_Pickaxe_Small.svg";
	case MeleeToolType::Shovel:
		return L"loadout_Melee_Shovel_Small.svg";
	case MeleeToolType::Drill:
		return L"loadout_Melee_Drill_Small.svg";
	default:
		return L"";
	}
}

void UIChallengeMode_Leaderboard::updateInteraction(float dt)
{
	m_ui_list->updateInteraction(dt);

	LeaderboardManager& leaderboardMan = Network::getInstance()->getLeaderboardManager();
	I_Leaderboard& leaderboard = leaderboardMan.get(m_leaderboadHandle);
	if (m_leaderboadHandle == 0 && Network::getInstance()->m_steamConnected) {
		// Fetch leaderboard entries from server
		m_leaderboadHandle = leaderboardMan.findLeaderboard(m_leaderboardIdentifier);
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

void UIChallengeMode_Leaderboard::applyLocalization()
{
	for (size_t i = 0; i < m_localizedTextComponents.size(); i++)
		m_localizedTextComponents[i].first->setText(Localization::getWString(m_localizedTextComponents[i].second));
}

UIChallengeMode_Leaderboard::UIChallengeMode_Leaderboard(UIPosition position, bool showTools)
	: m_showTools(showTools)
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
			m_localizedTextComponents.push_back({ text, L"ui.challenge_mode.leaderboard_header" });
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

	const float itemHeight = 30.f;
	const float itemSpacing = 10.f;
	const float edgePadding = 10.f;
	const float toolIconSize = itemHeight - 3.f / 2;
	const float colRankWidth = 80.f;
	const float colScoreWidth = 100.f;
	const float colToolsWidth = 3 * toolIconSize + 2 * itemSpacing; // icon_sizes + icon_padding
	const float colNameWidth = (rect.width() - edgePadding * 2) - (colRankWidth + colScoreWidth + (m_showTools ? colToolsWidth : 0)) - (itemSpacing * 3);

	float headerOffset = edgePadding;
	{ // Header - Rank
		UIRect headerRect = UIRect(float2(), float2(colRankWidth, 30.f), HorAlign::Left, VerAlign::Top);
		std::shared_ptr<Text> text = std::make_shared<Text>(
			UIPosition(headerRect),
			UITextFormats::CreateFormat(UIFonts::GameUI::General(), 30.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			Localization::getInstance().getWString(L"ui.challenge_mode.leaderboard_rank"));
		text->setTranslation(rect.edge(HorAlign::Left, VerAlign::Top) + float2(headerOffset, 5.f));
		text->setSkew(-10.f, 0.f);
		m_group->addChild(text);
		m_localizedTextComponents.push_back({text, L"ui.challenge_mode.leaderboard_rank" });
		headerOffset += headerRect.width() + itemSpacing;
	}
	{ // Header - Name
		UIRect headerRect = UIRect(float2(), float2(colNameWidth, 30.f), HorAlign::Left, VerAlign::Top);
		std::shared_ptr<Text> text = std::make_shared<Text>(
			UIPosition(headerRect),
			UITextFormats::CreateFormat(UIFonts::GameUI::General(), 30.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			Localization::getInstance().getWString(L"ui.challenge_mode.leaderboard_user"));
		text->setTranslation(rect.edge(HorAlign::Left, VerAlign::Top) + float2(headerOffset, 5.f));
		text->setSkew(-10.f, 0.f);
		m_group->addChild(text);
		m_localizedTextComponents.push_back({ text, L"ui.challenge_mode.leaderboard_user" });
		headerOffset += headerRect.width() + itemSpacing;
	}
	{ // Header - Score
		UIRect headerRect = UIRect(float2(), float2(colScoreWidth, 30.f), HorAlign::Left, VerAlign::Top);
		std::shared_ptr<Text> text = std::make_shared<Text>(
			UIPosition(headerRect),
			UITextFormats::CreateFormat(UIFonts::GameUI::General(), 30.f, DWRITE_TEXT_ALIGNMENT_TRAILING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			Localization::getInstance().getWString(L"ui.challenge_mode.leaderboard_score"));
		text->setTranslation(rect.edge(HorAlign::Left, VerAlign::Top) + float2(headerOffset, 5.f));
		text->setSkew(-10.f, 0.f);
		m_group->addChild(text);
		m_localizedTextComponents.push_back({ text, L"ui.challenge_mode.leaderboard_score" });
		headerOffset += headerRect.width() + itemSpacing;
	}
	if (m_showTools) { // Header - Tools
		UIRect headerRect = UIRect(float2(), float2(colToolsWidth, 30.f), HorAlign::Left, VerAlign::Top);
		std::shared_ptr<Text> text = std::make_shared<Text>(
			UIPosition(headerRect),
			UITextFormats::CreateFormat(UIFonts::GameUI::General(), 30.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			Localization::getInstance().getWString(L"ui.challenge_mode.leaderboard_tools"));
		text->setTranslation(rect.edge(HorAlign::Left, VerAlign::Top) + float2(headerOffset, 5.f));
		text->setSkew(-10.f, 0.f);
		m_group->addChild(text);
		m_localizedTextComponents.push_back({ text, L"ui.challenge_mode.leaderboard_tools" });
		headerOffset += headerRect.width() + itemSpacing;
	}

}
