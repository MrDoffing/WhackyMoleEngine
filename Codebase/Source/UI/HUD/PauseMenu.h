#pragma once
#include "_UIWidgets.h"

class PauseMenu
{
private:
	std::shared_ptr<UIGroup> m_mainGroup;
	std::shared_ptr<Button> m_settingsButton;
	std::shared_ptr<Button> m_controlsButton;
	std::shared_ptr<Button> m_exitButton;

	int m_selectedButton = -1;
	void updateHover();
public:
	PauseMenu();
	~PauseMenu();
	void update();
	void drawUI();

	bool settingsButtonPressed();
	bool controlsButtonPressed();
	bool backButtonPressed();
};