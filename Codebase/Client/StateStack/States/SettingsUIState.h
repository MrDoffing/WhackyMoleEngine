#pragma once
#include "StateItem.h"

class SettingsUIState : public StateItem
{
private:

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

