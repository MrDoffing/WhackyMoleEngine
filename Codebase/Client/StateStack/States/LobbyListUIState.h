#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"

class LobbyListUIState : public StateItem
{
private:
	// Formats
	std::shared_ptr<TextFormat> m_buttonTextFormat;
	std::shared_ptr<TextFormat> m_generalTextFormat;

	// Drawables
	std::unique_ptr<Text> m_title;
	std::shared_ptr<Button> m_backButton;
	std::unique_ptr<Image> m_background;
	MouseIcon m_mouse;

	
	std::unique_ptr<Text> m_lobbyNumberDescriptor;
	std::unique_ptr<Text> m_lobbyPlayerDescriptor;
	std::unique_ptr<Text> m_lobbyStatusDescriptor;

	struct LobbyInfo
	{
		int m_lobbyID = UINT8_MAX;
		Text m_lobbyName;
		Text m_lobbyStatus;
		Text m_nrOfPlayers;
		Button m_joinButton;
	};

	std::vector<std::shared_ptr<LobbyInfo>> m_lobbies;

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