#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"

// UI examples to showcase how they work
class StartUIState : public StateItem
{
private:
	std::unique_ptr<Text> m_title;
	std::unique_ptr<Button> m_playButton;
	std::unique_ptr<Button> m_sandboxButton;
	std::unique_ptr<Button> m_settingsButton;
	std::unique_ptr<Button> m_controlsButton;
	std::unique_ptr<Button> m_testingStateButton;
	std::unique_ptr<Button> m_exitButton;

	std::unique_ptr<Image> m_background;
public:
	StartUIState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};