#pragma once
#include "StateItem.h"

class StartUIState : public StateItem
{
private:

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

