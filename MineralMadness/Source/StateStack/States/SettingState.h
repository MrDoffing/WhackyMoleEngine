#pragma once
#include "StateItem.h"

class SettingState : public StateItem
{
private:

public:
	SettingState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

