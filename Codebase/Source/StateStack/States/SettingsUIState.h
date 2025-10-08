#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "SettingsUI.h"
#include "CommonMenuFoundation.h"
#include "GroupMatchmakingWidget.h"
#include "Events.h"

class SettingsUIState : public StateItem, public CommonMenuFoundation, public EventListener
{
private:
	enum Tab { VIDEO, AUDIO, CONTROLS };

	//TEST
	std::shared_ptr<Image> SettingsTest;
	//TEST


	std::unique_ptr<Text> m_title;

	std::shared_ptr<GroupMatchmakingWidget> m_groupMatchmakingWidget;

	std::unique_ptr<Button> m_resetButton;
	std::unique_ptr<Button> m_benchmarkButton;
	std::unique_ptr<Button> m_videoButton;
	std::unique_ptr<Button> m_audioButton;
	std::unique_ptr<Button> m_controlsButton;
	std::unique_ptr<Button> m_mapButton;

	std::unique_ptr<Checkbox> m_vsyncBox;
	std::unique_ptr<Checkbox> m_bloomBox;
	std::unique_ptr<Checkbox> m_volLightBox;
	std::unique_ptr<Checkbox> m_fxaaBox;

	std::unique_ptr<Slider> m_vibrationSlider;
	std::unique_ptr<Slider> m_controllerSensitivitySlider;
	std::unique_ptr<Slider> m_mouseSensitivitySlider;
	std::unique_ptr<Slider> m_fovSlider;
	std::unique_ptr<Slider> m_masterVolumeSlider;
	std::unique_ptr<Slider> m_musicVolumeSlider;
	std::unique_ptr<Slider> m_effectVolumeSlider;

	std::unique_ptr<DropDownSelection> m_ssaoList;
	std::unique_ptr<DropDownSelection> m_resolutionList;
	std::unique_ptr<DropDownSelection> m_screenModeList;
	std::unique_ptr<DropDownSelection> m_mossQualityList;

	std::unique_ptr<PlainSquare> m_buttonBackground;

	Tab m_currentTab = VIDEO;

	bool m_showResolutionSetting = false;
	UINT m_windowWidth = 1280;
	UINT m_windowHeight = 720;

	void updateVideoTab();
	void updateAudioTab();
	void updateControlsTab();

	void setCurrentResolution();
	void setCurrentMossQuality();
	void createResizeEvent(UINT width, UINT height);
	void updateScreenMode();
	void updateResolution();
	void updateMossQuality();

	bool m_leaveState = false;
	void onEvent(const Event* e) override;

public:
	SettingsUIState();

	void init() override;
	void destruct() override;
	void update(float dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};

