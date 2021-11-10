#pragma once
#include "StateItem.h"
#include "StateStack.h"
#include "_UIWidgets.h"

class MenuState : public StateItem
{
private:
	StateStack m_UIstateStack = StateStack("UI");
	MouseIcon m_mouse;
public:
	MenuState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

