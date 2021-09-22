#pragma once
#include "UITabItem.h"

class GameSettingsTab : public UITabItem
{
private:

public:
	GameSettingsTab();

	void update(double dt) override;
	void select() override;
	void deselect() override;
	void draw() override;
};

