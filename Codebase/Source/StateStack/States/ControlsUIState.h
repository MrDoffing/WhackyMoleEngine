#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "CommonMenuFoundation.h"

// This is only a temp state for the internal testing,
// Later on controls will be moved to settings under the tabsystem for when you can actually customize them

class ControlsUIState : public StateItem, public CommonMenuFoundation
{
private:
	std::unique_ptr<Text> m_howToPlayTitle;
	std::unique_ptr<Text> m_howToPlay;
	std::unique_ptr<Text> m_actions;

	std::unique_ptr<Text> m_controlsTitle;
	std::unique_ptr<Text> m_controls;

	std::unique_ptr<Button> m_backButton;
	std::unique_ptr<Button> m_tutorialButton;

	std::unique_ptr<DropDownSelection> m_presetSelector;

	std::unique_ptr<PlainSquare> m_backgroundBoxInfo;
	std::unique_ptr<PlainSquare> m_backgroundBoxControls;
	std::unique_ptr<PlainSquare> m_backgroundBoxIcons;

	std::wstring m_keyboardControls;
	std::wstring m_xboxController;
	std::wstring m_playstationController;
	std::wstring m_nintendoController;
	std::wstring m_actionsString;

	std::unique_ptr<Text> m_iconsTitle;
	std::shared_ptr<Image> m_info1;
	std::unique_ptr<Text> m_deposit;
	std::shared_ptr<Image> m_info2;
	std::unique_ptr<Text> m_hotspot;
public:
	ControlsUIState();

	void init() override;
	void destruct() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

