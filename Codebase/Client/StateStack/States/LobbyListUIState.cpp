#include "pch.h"
#include "LobbyListUIState.h"
#include "Client.h"
#include "States.h"
#include "GamePadHandler.h"

LobbyListUIState::LobbyListUIState() : StateItem("LobbyListUIState")
{
	std::shared_ptr<TextFormat> mainTitleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 60.0f);
	m_buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_generalTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	m_generalTextFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
	m_generalTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_backButton = std::make_shared<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 50.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), m_buttonTextFormat, L"BACK", 10.0f);

	float2 screenSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	{ // Server List Section
		float padding = 20;
		float2 sectionPos(screenSize.x / 2, screenSize.y / 2);
		float2 sectionSize(120 + 150 + 150 + 200 + 150, 500);
		{ // Main Section
			float2 pos = sectionPos;
			m_serverListSection = std::make_shared<UIGroup>();
			m_serverListSection->setTranslation(pos);
		}
		{ // title
			m_title = std::make_shared<Text>(GridPosition(float2(), float2(1000.0f, 60.f), HorAlign::Center, VerAlign::Bottom), mainTitleTextFormat, L"Lobby list");
			m_title->setTranslation(0, -sectionSize.y / 2 - 25);
			m_serverListSection->addChild(m_title);
		}
		{ // Background
			float2 pos(0, 0);
			float2 size = sectionSize;
			std::shared_ptr<PlainSquare> shape = std::make_shared<PlainSquare>(GridPosition(pos, size));
			m_serverListSection->addChild(shape);
			shape->setRoundness(5.0f);
			shape->setOpacity(0.5f);
			shape->setOutlineRender(true);
			shape->setColor(0x000000);
			shape->setOutlineColor(0xffffff);
		}
		float2 headerSectionSize(sectionSize.x, 50);
		{ // Column Headers
			std::shared_ptr<UIGroup> headerSection = std::make_shared<UIGroup>();
			m_serverListSection->addChild(headerSection);
			headerSection->setTranslation(0, -sectionSize.y / 2 + headerSectionSize.y / 2);
			float2 columnPosOffset = float2(-headerSectionSize.x / 2, 0);
			{ // Header background
				float2 pos(0, 0);
				float2 size = headerSectionSize;
				std::shared_ptr<PlainSquare> shape = std::make_shared<PlainSquare>(GridPosition(pos, size));
				headerSection->addChild(shape);
				shape->setRoundness(5.0f);
				shape->setOpacity(1.f);
				shape->setOutlineRender(true);
				shape->setColor(0x000000);
				shape->setOutlineColor(0xffffff);
			}
			{ // Lobby ID
				float2 columnSize(120, headerSectionSize.y);
				float2 columnPos = columnPosOffset;
				columnPosOffset.x += columnSize.x;

				float2 pos = columnPos + float2(padding, 0);
				float2 size = columnSize - float2(padding, 0);
				std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), m_generalTextFormat, L"Lobby");
				headerSection->addChild(shape);
			}
			{ // Lobby Name
				float2 columnSize(150, headerSectionSize.y);
				float2 columnPos = columnPosOffset;
				columnPosOffset.x += columnSize.x;

				float2 pos = columnPos + float2(padding, 0);
				float2 size = columnSize - float2(padding, 0);
				std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), m_generalTextFormat, L"Name");
				headerSection->addChild(shape);
			}
			{ // Player count
				float2 columnSize(150, headerSectionSize.y);
				float2 columnPos = columnPosOffset;
				columnPosOffset.x += columnSize.x;

				float2 pos = columnPos + float2(padding, 0);
				float2 size = columnSize - float2(padding, 0);
				std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), m_generalTextFormat, L"Players");
				headerSection->addChild(shape);
			}
			{ // Spectator Count
				float2 columnSize(200, headerSectionSize.y);
				float2 columnPos = columnPosOffset;
				columnPosOffset.x += columnSize.x;

				float2 pos = columnPos + float2(padding, 0);
				float2 size = columnSize - float2(padding, 0);
				std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), m_generalTextFormat, L"Spectators");
				headerSection->addChild(shape);
			}
			{ // Lobby Status (Open, Full, InMatch)
				float2 columnSize(150, headerSectionSize.y);
				float2 columnPos = columnPosOffset;
				columnPosOffset.x += columnSize.x;

				float2 pos = columnPos + float2(padding, 0);
				float2 size = columnSize - float2(padding, 0);
				std::shared_ptr<Text> shape = std::make_shared<Text>(GridPosition(pos, size, HorAlign::Left, VerAlign::Center), m_generalTextFormat, L"Status");
				headerSection->addChild(shape);
			}
			{ // Lobby Type? (Default, Custom)

			}
		}
		{ // lobby list item container
			m_serverList_scrollableList = std::make_shared<ScrollableList>();
			m_serverList_scrollableList->setGridPosition(GridPosition(
				float2(),
				float2(sectionSize.x, sectionSize.y - headerSectionSize.y),
				HorAlign::Center, VerAlign::Top));
			m_serverList_scrollableList->setTranslation(0, -sectionSize.y / 2 + headerSectionSize.y);
			m_serverList_scrollableList->setItemPadding(15);
			m_serverList_scrollableList->setEdgePadding(0, 0, 15, 15);
			m_serverListSection->addChild(m_serverList_scrollableList);
		}
		{ // Join Button
			float2 pos = float2(-sectionSize.x / 2 + +100, sectionSize.y / 2 + 50);
			float2 size(150, 50);
			m_serverList_joinButton = std::make_shared<Button>(GridPosition(float2(), size), m_buttonTextFormat, L"Join");
			m_serverListSection->addChild(m_serverList_joinButton);
			m_serverList_joinButton->setTranslation(pos);
			m_serverList_joinButton->setButtonColor(Color(0x000000, 1.0f), Color(0x202020, 1.0f), Color(0x404040, 1.0f));
			m_serverList_joinButton->setButtonOutlineColor(Color(0xffffff, 1.0f), Color(0xffffff, 1.0f), Color(0xffffff, 1.0f));
		}
	}
}

void LobbyListUIState::init()
{

}

void LobbyListUIState::update(double dt)
{
	if (Client::getInstance()->m_gameState != ClientGameState::lobbyList)
	{
		if (Client::getInstance()->m_gameState == ClientGameState::lobby)
		{
			push<LobbyUIState>();
		}
		else if (Client::getInstance()->m_gameState == ClientGameState::disconnected || Client::getInstance()->m_gameState == ClientGameState::offline)
		{
			pop_one(false);
		}
	}

	if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadPressed(GamePadButton::B))
	{
		Client::getInstance()->resetClientInfo();
		pop_one(false);
	}

	float x = (float)Graphics::getInstance()->getClientSize().x;
	float y = (float)Graphics::getInstance()->getClientSize().y;
	if (x * 9.0f / 16.0f > y)
		y = x * 9.0f / 16.0f;
	else
		x = y * 16.0f / 9.0f;
	m_background->setAbsolutePosition(0.0f, x, 0.0f, y);

	const std::vector<NetShared::LobbyInfo>& lobbyInfo = Client::getInstance()->m_lobbys;

	// create lobby list items on demand
	float padding = 20;
	float itemHeight = 25;
	if (lobbyInfo.size() != m_lobbyListItems.size()) {
		m_lobbyListItems.resize(lobbyInfo.size());
		m_serverList_scrollableList->clearItems();
		for (size_t i = 0; i < m_lobbyListItems.size(); i++)
		{
			if (m_lobbyListItems[i].get() == nullptr)
				m_lobbyListItems[i] = std::make_shared<LobbyListItem>();
			m_serverList_scrollableList->addItem(m_lobbyListItems[i]);
		}
	}
	// update lobby list
	for (size_t i = 0; i < m_lobbyListItems.size(); i++)
	{
		m_lobbyListItems[i]->set(lobbyInfo[i]);
	}

	// update join button
	int lobbySelection = m_serverList_scrollableList->getSelectedIndex();
	m_serverList_joinButton->setVisibility(lobbySelection != -1);
	if (m_serverList_joinButton->checkMouseClick()) {
		if (lobbySelection != -1) {
			const NetShared::LobbyInfo& lobby = lobbyInfo[lobbySelection];
			if (lobby.inLobby)
				Client::getInstance()->joinLobby(lobby.id);
			else
				Client::getInstance()->spectateLobby(lobby.id);
		}
	}

	m_serverList_scrollableList->updateInteraction();
}

void LobbyListUIState::draw()
{
}

void LobbyListUIState::drawUI()
{
	Graphics2D::BeginDraw();

	std::vector<NetShared::LobbyInfo>* lobbyInfo = &Client::getInstance()->m_lobbys;

	m_background->render();
	m_title->render();
	m_backButton->render();

	m_serverListSection->render();

	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
	{
		m_mouse.render();
	}

	Graphics2D::EndDraw();
}

void LobbyListUIState::play()
{
	m_background = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"mine.png");

	IO::get()->setMouseModeAbsolute();
	Client::getInstance()->m_networkActive = true;
}

void LobbyListUIState::pause()
{
	m_background.reset();
}

void LobbyListUIState::restart()
{
}
