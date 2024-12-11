#pragma once
#include "StateItem.h"
#include "StateStack.h"
#include "Events.h"
#include "Sound.h"

class MenuState : public StateItem, public EventListener
{
private:
	StateStack m_UIstateStack = StateStack("UI");

	Sound m_menuMusic;

	void onEvent(const Event* e) override;
public:
	MenuState();
	~MenuState();

	void init() override;
	void destruct() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

