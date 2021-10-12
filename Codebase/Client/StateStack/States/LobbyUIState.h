#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"

class LobbyUIState : public StateItem
{
private:
	struct LobbyPlayer
	{
		std::unique_ptr<Text> m_playerName;
		std::unique_ptr<Checkbox> m_playerReady;
	};

	// Formats
	std::unique_ptr<TextFormat> m_buttonTextFormat;

	// Drawables
	std::unique_ptr<Button> m_backButton;
	std::unique_ptr<Text> m_lobbyName;
	LobbyPlayer m_playerNames[8]; //Set a maximum number of players?
	std::unique_ptr<Button> m_readyButton;

public:
	LobbyUIState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

//Should include:
// * Lobby name
// * Chat window
// * Player information
//		* names
//		* colours
//		* ready status
//		* ping
// * Back button
// * Settings button
