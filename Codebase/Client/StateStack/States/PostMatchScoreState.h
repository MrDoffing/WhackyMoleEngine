#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "Client.h"
#include "ObjectRoot.h"

class PlayerScoreItem : public UIComponent {
private:

private:
	void draw(const D2D1::Matrix3x2F& transform) override {

	}

public:
	PlayerScoreItem(const ServerToClient::ScoreBoardEntry& scoreEntry) {
		std::shared_ptr<TextFormat> descriptiveTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 20.0f);
		descriptiveTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
		descriptiveTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

		float edgePadding = 10.f;

		float2 widgetSize(660 + edgePadding * 2, 50);

		{ // background (color)
			float2 pos(0, 0);
			float2 size = widgetSize;
			std::shared_ptr<UIRectangle> shape = std::make_shared<UIRectangle>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top));
			shape->setSolidFillColor(Color(scoreEntry.color, 0.5f));
			shape->setRoundness(5.f);
			UINode::addChild(shape);
		}

		struct ItemInfo {
			std::wstring text;
			float width;
		};
		std::vector<ItemInfo> items = {
			ItemInfo{std::wstring(scoreEntry.playerName.begin(), scoreEntry.playerName.end()), 250}, // name
			ItemInfo{std::to_wstring(scoreEntry.bankedScore), 90}, // score
			ItemInfo{std::to_wstring(scoreEntry.inventoryScore), 140}, // inventory
			ItemInfo{std::to_wstring(0), 90}, // kills
			ItemInfo{std::to_wstring(0), 90} // deaths
		};
		float headerXOffset = edgePadding;
		for (size_t i = 0; i < items.size(); i++)
		{
			float2 pos(headerXOffset, 0);
			float2 size(items[i].width, widgetSize.y);
			std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Top), descriptiveTextFormat, L"");
			shape->setText(items[i].text);
			UINode::addChild(shape);
			headerXOffset += items[i].width;
		}

		widgetSize.x = headerXOffset;

		setGridPosition(GridPosition(float2(), widgetSize));

	}

};

class PostMatchScoreState : public StateItem {
private:
	// Menu Foundation
	std::shared_ptr<Text> m_title;
	std::shared_ptr<Button> m_backButton;
	std::unique_ptr<Image> m_background;
	Cursor m_mouse;

	// Menu
	std::shared_ptr<UIGroup> m_group;

	std::shared_ptr<ObjectRoot> m_rootScene;

private:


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
