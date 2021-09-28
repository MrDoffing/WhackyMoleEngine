#pragma once
#include "StateItem.h"
#include "MenuState.h"
#include "SceneManager.h"

class PlayState : public StateItem
{
private:
	SceneManager m_sceneManager;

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

