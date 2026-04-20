#include "pch.h"
#include "UIChallengeMode_Rules.h"
#include "Palette.h"
#include "UIFonts.h"
#include "UITextFormats.h"
#include "Localization.h"
#include "LobbyCommon.h"

// Widgets
#include "Text.h"
#include "UIRectangle.h"
#include "UIShape.h"

void UIChallengeMode_Rules::updateInteraction(float dt)
{

}

UIChallengeMode_Rules::UIChallengeMode_Rules(UIPosition position)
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
	{ // ribbon footer background
		const float ribbonHeight = 35.f;
		const float ribbonWidth = rect.width() * 0.6f;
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
	{ // ribbon header background
		const float ribbonHeight = 35.f;
		const float ribbonWidth = rect.width() * 0.4f;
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
				Localization::getInstance().getWString(L"ui.challenge_mode.rules_header"));
			text->setSkew(-10.f, 0.f);
			text->setTranslation(rect.edge(HorAlign::Center, VerAlign::Top));
			m_group->addChild(text);
		}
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
	{ // Content Text
		// description
		UIRect contentRect(rect.inset(10.f));
		std::shared_ptr<Text> textDesc = std::make_shared<Text>(
			UIPosition(UIRect(contentRect.left, contentRect.top, contentRect.right, contentRect.top + 30.f * 3)),
			UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR),
			Localization::getInstance().getWString(L"ui.challenge_mode.rules_desc"));
		m_group->addChild(textDesc);

		// settings header
		std::shared_ptr<Text> settingsText = std::make_shared<Text>(
			UIPosition(UIRect(contentRect.left, textDesc->getUIPosition().getRect().bottom, contentRect.right, textDesc->getUIPosition().getRect().bottom + 40.f)),
			UITextFormats::CreateFormat(UIFonts::GameUI::General(), 30.f, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
			Localization::getInstance().getWString(L"ui.common.settings"));
		m_group->addChild(settingsText);
		{ // settings line left
			const float thickness = 5.f;
			const float2 center = settingsText->getUIPosition().getRect().edge(HorAlign::Center, VerAlign::Center);
			UIRect lineRect = UIRect(
				rect.left + 20.f, center.y - thickness / 2,
				center.x - 80.f, center.y + thickness / 2);
			std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(UIPosition(lineRect));
			shape->setSolidFillColor(UIPalette::White);
			Color colInner = UIPalette::White;
			Color colOuter = Color(colInner.getRGB(), 0.f);
			shape->getFillBrush().createLinearGradient(lineRect.edge(HorAlign::Right, VerAlign::Center), lineRect.edge(HorAlign::Left, VerAlign::Center), colInner, colOuter);
			m_group->addChild(shape);
		}
		{ // settings line right
			const float thickness = 5.f;
			const float2 center = settingsText->getUIPosition().getRect().edge(HorAlign::Center, VerAlign::Center);
			UIRect lineRect = UIRect(
				center.x + 80.f, center.y - thickness / 2,
				rect.right - 20.f, center.y + thickness / 2);
			std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(UIPosition(lineRect));
			shape->setSolidFillColor(UIPalette::White);
			Color colInner = UIPalette::White;
			Color colOuter = Color(colInner.getRGB(), 0.f);
			shape->getFillBrush().createLinearGradient(lineRect.edge(HorAlign::Left, VerAlign::Center), lineRect.edge(HorAlign::Right, VerAlign::Center), colInner, colOuter);
			m_group->addChild(shape);
		}

		const std::array<std::wstring, (int)GameModeType::LENGTH> gameModeLocalization = {
			L"", L"ui.lobby.ffa_4p", L"ui.lobby.ffa_8p", L"ui.lobby.teams_4v4", L"ui.lobby.teams_2v2v2v2", L"ui.lobby.adventure"
		};
		LobbySettings settings;
		settings.gamemode = GameModeType::FFA4P;
		settings.gameTime = 5;
		settings.pointsGoal = 99999;
		settings.pointsPerCart = 40;
		settings.cartRespawnTime = 10;
		std::vector<std::wstring> textLines = {
			Localization::getWString(L"ui.common.game_mode") + L": " + Localization::getWString(gameModeLocalization[(int)settings.gamemode]), // Game Mode
			Localization::getWString(L"ui.lobby.game_time") + L": " + std::to_wstring(settings.gameTime), // Game Time
			Localization::getWString(L"ui.lobby.points_to_win") + L": " + std::to_wstring(settings.pointsGoal), // Point To Win
			Localization::getWString(L"ui.lobby.number_of_carts") + L": " + std::to_wstring(settings.numberOfCarts),
			Localization::getWString(L"ui.lobby.points_per_cart") + L": " + std::to_wstring(settings.pointsPerCart),
			Localization::getWString(L"ui.lobby.cart_respawn_time") + L": " + std::to_wstring(settings.cartRespawnTime),
			Localization::getWString(L"ui.lobby.larry_count") + L": " + std::to_wstring(settings.wormCount),
			Localization::getWString(L"ui.lobby.minerals") + L": " + Localization::getWString(L"ui.common.medium"), // annoying to map from int to string so i hardcode this
			Localization::getWString(L"ui.lobby.map_size") + L": " + Localization::getWString(L"ui.common.medium"), // annoying to map from int to string so i hardcode this
			Localization::getWString(L"ui.lobby.hotspots") + L": " + Localization::getWString(L"ui.common.medium"), // annoying to map from int to string so i hardcode this
			Localization::getWString(L"ui.lobby.powerups") + L": " + Localization::getWString(L"ui.common.medium"), // annoying to map from int to string so i hardcode this
		};
		for (size_t i = 0; i < textLines.size(); i++)
		{
			UIRect lineRect(contentRect.left, settingsText->getUIPosition().getRect().bottom + 30.f * i, contentRect.right, settingsText->getUIPosition().getRect().bottom + 30.f * i + 30.f);
			std::shared_ptr<Text> lineText = std::make_shared<Text>(
				UIPosition(lineRect),
				UITextFormats::CreateFormat(UIFonts::GameUI::General(), 25.f, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR),
				textLines[i]);
			m_group->addChild(lineText);
		}
	}
}
