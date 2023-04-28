#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "NetworkUtility.h"

class LobbyListUIState : public StateItem
{
private:
	// Formats
	std::shared_ptr<TextFormat> m_buttonTextFormat;
	std::shared_ptr<TextFormat> m_generalTextFormat;

	// Drawables
	std::shared_ptr<Text> m_title;
	std::shared_ptr<Button> m_backButton;
	std::unique_ptr<Image> m_background;
	Cursor m_mouse;

	class LobbyListItem : public UIComponent
	{
	private:
		NetShared::LobbyInfo m_lobbyInfo;
		std::shared_ptr<UIGroup> m_group;
		std::shared_ptr<Text> m_text_id;
		std::shared_ptr<Text> m_text_name;
		std::shared_ptr<Text> m_text_players;
		std::shared_ptr<Text> m_text_spectators;
		std::shared_ptr<Text> m_text_status;

		bool m_isSelected = false;

	private:
		void scale() override {}
		void update() override {}
		void draw(const D2D1::Matrix3x2F& transform) override {}
	public:

		void set(const NetShared::LobbyInfo& lobbyInfo) {
			m_lobbyInfo = lobbyInfo;

			m_text_id->setText(std::to_wstring(lobbyInfo.id));
			std::wstring wname = std::wstring(lobbyInfo.name.begin(), lobbyInfo.name.end());
			m_text_name->setText(wname);
			m_text_players->setText(std::to_wstring(lobbyInfo.nrOfPlayers) + L" / " + std::to_wstring(lobbyInfo.nrOfMaxPlayers));
			m_text_spectators->setText(std::to_wstring(lobbyInfo.nrOfSpectators));
			std::wstring status;
			if (!lobbyInfo.inLobby)
				status = L"In Match";
			else if (lobbyInfo.nrOfPlayers == lobbyInfo.nrOfMaxPlayers)
				status = L"Full";
			else
				status = L"Open";
			m_text_status->setText(status);
		}

		LobbyListItem() {
			std::shared_ptr<TextFormat> generalTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 25.0f);
			generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
			generalTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

			float padding = 20;
			float columnOffset = 0;
			float columnHeight = 25;
			{ // lobby
				float columnWidth = 120;
				float2 pos(columnOffset + padding, 0);
				float2 size(columnWidth - padding, columnHeight);
				m_text_id = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), generalTextFormat, L"Lobby");
				columnOffset += columnWidth;
			}
			{ // name
				float columnWidth = 150;
				float2 pos(columnOffset + padding, 0);
				float2 size(columnWidth - padding, columnHeight);
				m_text_name = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), generalTextFormat, L"Name");
				columnOffset += columnWidth;
			}
			{ // players
				float columnWidth = 150;
				float2 pos(columnOffset + padding, 0);
				float2 size(columnWidth - padding, columnHeight);
				m_text_players = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), generalTextFormat, L"Players");
				columnOffset += columnWidth;
			}
			{ // spectators
				float columnWidth = 200;
				float2 pos(columnOffset + padding, 0);
				float2 size(columnWidth - padding, columnHeight);
				m_text_spectators = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), generalTextFormat, L"Spectators");
				columnOffset += columnWidth;
			}
			{ // status
				float columnWidth = 150;
				float2 pos(columnOffset + padding, 0);
				float2 size(columnWidth - padding, columnHeight);
				m_text_status = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), generalTextFormat, L"Status");
				columnOffset += columnWidth;
			}

			setGridPosition(GridPosition(float2(), float2(columnOffset, columnHeight), HorAlign::Left, VerAlign::Top));
			m_group = std::make_shared<UIGroup>();
			m_group->setTranslation(0, columnHeight / 2); // vertical center

			UINode::addChild(m_group);
			m_group->addChild(m_text_id);
			m_group->addChild(m_text_name);
			m_group->addChild(m_text_players);
			m_group->addChild(m_text_spectators);
			m_group->addChild(m_text_status);
		}
	};

	std::vector<std::shared_ptr<LobbyListItem>> m_lobbyListItems;

	std::shared_ptr<UIGroup> m_serverListSection;
	std::shared_ptr<ScrollableList> m_serverList_scrollableList;

	std::shared_ptr<Button> m_serverList_joinButton;

public:
	LobbyListUIState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};