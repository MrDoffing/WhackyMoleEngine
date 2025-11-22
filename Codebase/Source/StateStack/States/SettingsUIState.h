#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "SettingsUI.h"
#include "CommonMenuFoundation.h"
#include "GroupMatchmakingWidget.h"
#include "Events.h"

class ScrollableList;

class SettingsUIState : public StateItem, public CommonMenuFoundation, public EventListener
{
private:
	enum Tab { VIDEO, AUDIO, CONTROLS, LANGUAGE };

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
	std::shared_ptr<Button> m_languageTabButton;
	std::shared_ptr<Button> m_mapButton;
	std::shared_ptr<Text> m_languageLabel;
	std::shared_ptr<ScrollableList> m_languageList;

	// Language selection data
	std::vector<std::pair<std::wstring, std::string>> m_languageOptions; // display name, language code (or "STEAM")
	int m_languageIndex = 0;

	std::shared_ptr<TextFormat> m_buttonTextFormat;
	std::shared_ptr<TextFormat> m_mainTitleTextFormat;
	std::shared_ptr<TextFormat> m_titleTextFormat;
	std::shared_ptr<TextFormat> m_sliderBodyFormat;
	std::shared_ptr<TextFormat> m_dropDownBodyFormat;
	std::shared_ptr<TextFormat> m_mapButtonFormat;

	std::shared_ptr<Checkbox> m_vsyncBox;
	std::shared_ptr<Checkbox> m_bloomBox;
	std::shared_ptr<Checkbox> m_volLightBox;
	std::shared_ptr<Checkbox> m_fxaaBox;
	std::shared_ptr<Checkbox> m_fpsBox;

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
	void updateLanguageTab();

	void setCurrentResolution();
	void setCurrentMossQuality();
	void createResizeEvent(UINT width, UINT height);
	void updateScreenMode();
	void updateResolution();
	void updateMossQuality();
	void applyLanguageSelection(int selectedIndex);
	void refreshLocalization();
	void applyLocalizationToStaticText();
	void buildLanguageControls();
	void buildVideoControls();
	void buildAudioControls();
	void buildControlsTabControls();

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

