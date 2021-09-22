#pragma once
#include "UITabItem.h"

class ControllsTab : public UITabItem
{
private:

public:
	ControllsTab();

	void update(double dt) override;
	void select() override;
	void deselect() override;
	void draw() override;
};

