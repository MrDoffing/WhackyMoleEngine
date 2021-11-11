#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"

class LobbyUIState : public StateItem
{
private:
	struct LobbyPlayer
	{
		std::shared_ptr<Checkbox> m_playerReady;
		std::shared_ptr<PlainSquare> m_color;
	};

	std::unique_ptr<Image> m_background;

	// Drawables
	std::shared_ptr<Button> m_backButton;
	std::shared_ptr<Text> m_lobbyName;
	std::shared_ptr<Text> m_countDown;
	LobbyPlayer m_playerNames[8]; //Set a maximum number of players?
	void nullifyPlayerNamesAndReady();
	std::shared_ptr<Button> m_readyButton;
	MouseIcon m_mouse;

	std::unique_ptr<Image> m_loadingImage;
	std::unique_ptr<Text> m_loadingText;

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
