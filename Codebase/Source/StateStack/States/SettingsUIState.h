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

	std::shared_ptr<UIGroup> m_UIRoot;

	//TEST
	std::shared_ptr<Image> SettingsTest;
	//TEST

	std::shared_ptr<SettingsUI> m_settings;


	std::shared_ptr<Text> m_title;

	std::shared_ptr<GroupMatchmakingWidget> m_groupMatchmakingWidget;

	std::shared_ptr<Button> m_resetButton;
	std::shared_ptr<Button> m_benchmarkButton;
	std::shared_ptr<Button> m_videoButton;
	std::shared_ptr<Button> m_audioButton;
	std::shared_ptr<Button> m_controlsButton;
	std::shared_ptr<Button> m_mapButton;

	std::shared_ptr<Checkbox> m_vsyncBox;
	std::shared_ptr<Checkbox> m_bloomBox;
	std::shared_ptr<Checkbox> m_volLightBox;
	std::shared_ptr<Checkbox> m_fxaaBox;

	std::shared_ptr<Slider> m_vibrationSlider;
	std::shared_ptr<Slider> m_controllerSensitivitySlider;
	std::shared_ptr<Slider> m_mouseSensitivitySlider;
	std::shared_ptr<Slider> m_fovSlider;
	std::shared_ptr<Slider> m_masterVolumeSlider;
	std::shared_ptr<Slider> m_musicVolumeSlider;
	std::shared_ptr<Slider> m_effectVolumeSlider;

	std::shared_ptr<DropDownSelection> m_ssaoList;
	std::shared_ptr<DropDownSelection> m_resolutionList;
	std::shared_ptr<DropDownSelection> m_screenModeList;
	std::shared_ptr<DropDownSelection> m_mossQualityList;

	std::shared_ptr<PlainSquare> m_buttonBackground;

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

