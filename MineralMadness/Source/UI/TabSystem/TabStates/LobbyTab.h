#pragma once
#include "UITabItem.h"

class LobbyTab : public UITabItem
{
private:

public:
	LobbyTab();

	void update(double dt) override;
	void select() override;
	void deselect() override;
	void draw() override;
};

