#pragma once
#include "UITabItem.h"

class GraphicsTab : public UITabItem
{
private:

public:
	GraphicsTab();

	void update(double dt) override;
	void select() override;
	void deselect() override;
	void draw() override;
};

