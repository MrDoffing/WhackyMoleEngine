#pragma once
#include "StateItem.h"

class CreditsUIState : public StateItem
{
private:

public:
	CreditsUIState();

	void init() override;
	void destruct() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

