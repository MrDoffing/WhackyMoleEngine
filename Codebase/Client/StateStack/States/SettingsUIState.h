#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"

class SettingsUIState : public StateItem
{
private:
	std::unique_ptr<Text> m_title;
	

	std::unique_ptr<Button> m_backButton;

	std::unique_ptr<Checkbox> m_vsyncBox;
	std::unique_ptr<Checkbox> m_bloomBox;
	std::unique_ptr<Slider> m_masterVolumeSlider;
	std::unique_ptr<Slider> m_musicVolumeSlider;
	std::unique_ptr<Slider> m_effectVolumeSlider;
	std::unique_ptr<DropDownSelection> m_ssaoList;
	std::unique_ptr<DropDownSelection> m_resolutionList;
	std::unique_ptr<DropDownSelection> m_screenModeList;

public:
	SettingsUIState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

