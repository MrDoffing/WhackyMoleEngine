#pragma once
#include "UITabItem.h"

class GamePropertiesTab : public UITabItem
{
private:

public:
	GamePropertiesTab();

	void update(double dt) override;
	void select() override;
	void deselect() override;
	void draw() override;
};

