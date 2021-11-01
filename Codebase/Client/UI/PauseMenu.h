#pragma once
#include "_UIWidgets.h"

class PauseMenu
{
private:
	std::unique_ptr<Button> m_settingsButton;
	std::unique_ptr<Button> m_controlsButton;
	std::unique_ptr<Button> m_exitButton;
public:
	PauseMenu();
	~PauseMenu();
	void update();
	void drawUI();

	bool settingsButtonPressed();
	bool controlsButtonPressed();
	bool backButtonPressed();
};