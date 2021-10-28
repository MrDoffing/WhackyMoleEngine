#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"

class SettingsUIState : public StateItem
{
private:
	std::unique_ptr<Text> m_title;

	std::unique_ptr<Button> m_backButton;
public:
	SettingsUIState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

