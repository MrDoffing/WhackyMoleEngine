#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"

class LobbyListUIState : public StateItem
{
private:
	// Formats
	std::unique_ptr<TextFormat> m_buttonTextFormat;

	// Drawables
	std::unique_ptr<Button> m_backButton;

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