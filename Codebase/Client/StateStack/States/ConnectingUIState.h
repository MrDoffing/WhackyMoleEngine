#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"

#define TIMEOUT 5.0

//This state is for when we are attempting to connect to a lobby or server
class ConnectingUIState : public StateItem, EventListener
{
private:
	// Formats
	std::shared_ptr<TextFormat> m_buttonTextFormat;

	// Drawables
	std::shared_ptr<Button> m_cancelButton;
	std::shared_ptr<Text> m_connectingText;

	//Utility variables
	double m_timer = 0.0;
	ConnectToServerOrLobby::ConnectTo m_connectionType = ConnectToServerOrLobby::ConnectTo::Nothing;

	//Event
	void onEvent(const Event* e) override;

public:
	ConnectingUIState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};
