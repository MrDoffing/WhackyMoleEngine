#pragma once
#include "StateItem.h"
#include "SceneManager.h"
#include "_UIWidgets.h"

class PlayState : public StateItem
{
private:
	SceneManager m_sceneManager;

	// UI examples to showcase how they work
	TextFormat m_formatExample;
	Text m_textExample;
	//Image m_imageExample;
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

