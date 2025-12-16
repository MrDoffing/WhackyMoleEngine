#pragma once
#include "_UIWidgets.h"
#include "EventListener.h"

class PauseMenu : public EventListener
{
private:
	std::shared_ptr<UIGroup> m_mainGroup;
	std::shared_ptr<Button> m_settingsButton;
	std::shared_ptr<Button> m_exitButton;

	int m_selectedButton = -1;
	void updateHover();
	void refreshLocalization();
public:
	PauseMenu();
	~PauseMenu();
	void update();
	void drawUI();

	bool settingsButtonPressed();
	bool backButtonPressed();

	void onEvent(const Event* e) override;
};