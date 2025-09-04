#pragma once
#include "StateItem.h"

class LoadingState : public StateItem
{
private:

public:
	LoadingState();

	void init() override;
	void destruct() override;
	void update(float dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

