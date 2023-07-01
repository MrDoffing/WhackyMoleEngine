#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "Client.h"
#include "ObjectRoot.h"
#include "CommonMenuFoundation.h"

class PlayerScoreItem : public UIComponent {
private:
	enum class ScoreboardElements : uint8_t {
		Name,
		Score,
		Inventory,
		Kills,
		Deaths,
		LENGTH
	};
	std::array<std::shared_ptr<Text>, (uint8_t)ScoreboardElements::LENGTH> m_uiTexts;
	std::shared_ptr<UIRectangle> m_uiBackground;

private:
	void draw(const D2D1::Matrix3x2F& transform) override {

	}

public:

	void setData(const ServerToClient::ScoreBoardEntry& scoreEntry) {
		std::wstring texts[(uint8_t)ScoreboardElements::LENGTH] = {
			std::wstring(scoreEntry.playerName.begin(), scoreEntry.playerName.end()),
			std::to_wstring(scoreEntry.bankedScore),
			std::to_wstring(scoreEntry.inventoryScore),
			std::to_wstring(scoreEntry.kills),
			std::to_wstring(scoreEntry.deaths),
		};
		for (size_t i = 0; i < m_uiTexts.size(); i++)
			m_uiTexts[i]->setText(texts[i]);
		m_uiBackground->setSolidFillColor(Color(scoreEntry.color, 0.5f));
	}

	PlayerScoreItem() {
		std::shared_ptr<TextFormat> descriptiveTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
		descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
		descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

		float edgePadding = 10.f;

		float2 widgetSize(660 + edgePadding * 2, 50);

		{ // background (color)
			float2 pos(0, 0);
			float2 size = widgetSize;
			std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top));
			shape->setSolidFillColor(Color(0xffffff, 0.15f));
			shape->setRoundness(5.f);
			UINode::addChild(shape);
			m_uiBackground = shape;
		}

		float elementWidths[(uint8_t)ScoreboardElements::LENGTH] = {
			250,	// name
			90,		// score
			140,	// inventory
			90,		// kills
			90		// deaths
		};
		float headerXOffset = edgePadding;
		for (size_t i = 0; i < m_uiTexts.size(); i++)
		{
			float2 pos(headerXOffset, 0);
			float2 size(elementWidths[i], widgetSize.y);
			std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), descriptiveTextFormat, L"---");
			UINode::addChild(shape);
			m_uiTexts[i] = shape;
			headerXOffset += elementWidths[i];
		}

		widgetSize.x = headerXOffset;

		setGridPosition(GridPosition(float2(), widgetSize));

	}

};

class PostMatchScoreState : public StateItem, public CommonMenuFoundation
{
private:
	// Menu Foundation
	std::shared_ptr<Text> m_title;
	std::shared_ptr<Button> m_backButton;

	// Menu
	std::shared_ptr<UIGroup> m_group;

	std::shared_ptr<ObjectRoot> m_rootScene;

	std::array<std::shared_ptr<PlayerScoreItem>, MAX_PLAYERS_LOBBY> m_scoreboardEntries;
	bool m_hasInitScore = false;

private:
	void initScoreboard(std::array<ServerToClient::ScoreBoardEntry, MAX_PLAYERS_LOBBY> entries);

public:
	PostMatchScoreState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};
