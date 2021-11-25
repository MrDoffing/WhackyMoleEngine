#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"

// This is only a temp state for the internal testing,
// Later on controls will be moved to settings under the tabsystem for when you can actually customize them

class ControlsUIState : public StateItem
{
private:
	std::unique_ptr<Text> m_howToPlayTitle;
	std::unique_ptr<Text> m_howToPlay;
	std::unique_ptr<Text> m_actions;

	std::unique_ptr<Text> m_controlsTitle;
	std::unique_ptr<Text> m_controls;

	std::unique_ptr<Button> m_backButton;
	std::unique_ptr<Image> m_background;

	std::unique_ptr<DropDownSelection> m_presetSelector;

	std::unique_ptr<PlainSquare> m_backgroundBoxInfo;
	std::unique_ptr<PlainSquare> m_backgroundBoxControls;

	std::wstring m_keyboardControls;
	std::wstring m_controllerPreset1;
	std::wstring m_controllerPreset2;
	std::wstring m_controllerPreset3;
	std::wstring m_actionsString;

	MouseIcon m_mouse;
public:
	ControlsUIState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

