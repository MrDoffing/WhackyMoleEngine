#pragma once
#include "StateItem.h"

class StartState : public StateItem
{
private:

public:
	StartState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

