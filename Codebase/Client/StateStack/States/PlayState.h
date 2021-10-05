#pragma once
#include "StateItem.h"
#include "MenuState.h"
#include "SceneManager.h"
#include "_UIWidgets.h"

class PlayState : public StateItem
{
private:
	SceneManager m_sceneManager;

	// UI examples to showcase how they work
	std::unique_ptr<TextFormat> m_textFormat;
	std::unique_ptr<Button> m_testButton;

public:
	PlayState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

