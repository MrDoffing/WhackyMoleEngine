#include "pch.h"
#include "SettingsUIState.h"
#include "AudioController.h"
#include "Network.h"
#include "GamePadHandler.h"
#include "Settings.h"
#include "RemapUIState.h"
#include "Localization.h"
#include "ScrollableList.h"
#include "UIEvents.h"
#include "steam_api.h"
#include <algorithm>

// local UTF-8 to UTF-16 converter for displaying language names from JSON
static std::wstring utf8ToWstring(const std::string& str)
{
    if (str.empty()) return std::wstring();
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, str.data(), (int)str.size(), NULL, 0);
    std::wstring wstr(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.data(), (int)str.size(), wstr.data(), size_needed);
    return wstr;
}

// map Steam language identifiers to our language codes
static std::string getSteamLanguageCodeOrDefault()
{
    if (!(SteamAPI_Init() && SteamApps()))
        return "en";

    const char* steamLanguage = SteamApps()->GetCurrentGameLanguage();
    if (!steamLanguage)
        return "en";

    std::string langCode = steamLanguage;
    if (langCode == "arabic") langCode = "ar";
    else if (langCode == "bulgarian") langCode = "bg-BG";
    else if (langCode == "czech") langCode = "cs-CZ";
    else if (langCode == "danish") langCode = "da-DK";
    else if (langCode == "german") langCode = "de-DE";
    else if (langCode == "greek") langCode = "el-GR";
    else if (langCode == "english") langCode = "en";
    else if (langCode == "spanish") langCode = "es-ES";
    else if (langCode == "latam") langCode = "es-MX";
    else if (langCode == "finnish") langCode = "fi-FI";
    else if (langCode == "french") langCode = "fr-FR";
    else if (langCode == "hungarian") langCode = "hu-HU";
    else if (langCode == "indonesian") langCode = "id-ID";
    else if (langCode == "italian") langCode = "it-IT";
    else if (langCode == "japanese") langCode = "ja-JP";
    else if (langCode == "koreana") langCode = "ko-KR";
    else if (langCode == "norwegian") langCode = "nb-NO";
    else if (langCode == "dutch") langCode = "nl-NL";
    else if (langCode == "polish") langCode = "pl-PL";
    else if (langCode == "brazilian") langCode = "pt-BR";
    else if (langCode == "portuguese") langCode = "pt-PT";
    else if (langCode == "romanian") langCode = "ro-RO";
    else if (langCode == "russian") langCode = "ru-RU";
    else if (langCode == "swedish") langCode = "sv-SE";
    else if (langCode == "turkish") langCode = "tr-TR";
    else if (langCode == "schinese") langCode = "zh-Hans-CN";
    else if (langCode == "tchinese") langCode = "zh-Hant-TW";
    else langCode = "en";
    return langCode;
}

void SettingsUIState::applyLocalizationToStaticText()
{
	if (m_title)
		m_title->setText(Localization::getWString(L"ui.common.settings"));
	if (m_resetButton)
		m_resetButton->setText(Localization::getWString(L"ui.common.reset"));
	if (m_benchmarkButton)
		m_benchmarkButton->setText(Localization::getWString(L"ui.settings.benchmark"));
	if (m_videoButton)
		m_videoButton->setText(Localization::getWString(L"ui.settings.video"));
	if (m_audioButton)
		m_audioButton->setText(Localization::getWString(L"ui.settings.audio"));
	if (m_controlsButton)
		m_controlsButton->setText(Localization::getWString(L"ui.settings.controls"));
	if (m_languageTabButton)
		m_languageTabButton->setText(Localization::getWString(L"ui.settings.language"));
	if (m_languageLabel)
		m_languageLabel->setText(Localization::getWString(L"ui.settings.language"));
	if (m_masterVolumeSlider)
		m_masterVolumeSlider->setText(Localization::getWString(L"ui.settings.master_volume"));
	if (m_musicVolumeSlider)
		m_musicVolumeSlider->setText(Localization::getWString(L"ui.settings.music_volume"));
	if (m_effectVolumeSlider)
		m_effectVolumeSlider->setText(Localization::getWString(L"ui.settings.effects_volume"));
	if (m_mouseSensitivitySlider)
		m_mouseSensitivitySlider->setText(Localization::getWString(L"ui.settings.mouse_sensitivity"));
	if (m_controllerSensitivitySlider)
		m_controllerSensitivitySlider->setText(Localization::getWString(L"ui.settings.controller_sensitivity"));
	if (m_vibrationSlider)
		m_vibrationSlider->setText(Localization::getWString(L"ui.settings.vibration"));
	if (m_mapButton)
		m_mapButton->setText(Localization::getWString(L"ui.settings.customize_controls"));
}

void SettingsUIState::buildLanguageControls()
{
	const auto& nameToPath = Localization::getInstance().getLanguageNameToPath();

	std::vector<std::pair<std::wstring, std::string>> languages;
	languages.reserve(nameToPath.size());
	for (const auto& kv : nameToPath)
	{
		languages.emplace_back(utf8ToWstring(kv.first), kv.second.stem().string());
	}

	std::sort(languages.begin(), languages.end(), [](const auto& a, const auto& b) { return a.first < b.first; });

	std::wstring steamLabel = Localization::getWString(L"ui.settings.language_via_steam");
	if (steamLabel == L"ui.settings.language_via_steam")
		steamLabel = L"Let Steam decide";

	m_languageOptions.clear();
	m_languageOptions.emplace_back(steamLabel, std::string("STEAM"));
	m_languageOptions.insert(m_languageOptions.end(), languages.begin(), languages.end());

	const std::string steamCode = getSteamLanguageCodeOrDefault();
	std::string preferredCode = Settings::getPreferredLanguageCode();
	if (preferredCode.empty())
		preferredCode = "STEAM";

	if (preferredCode == "STEAM")
	{
		m_languageIndex = 0;
	}
	else
	{
		m_languageIndex = 0;
		for (size_t i = 0; i < m_languageOptions.size(); ++i)
		{
			if (m_languageOptions[i].second == preferredCode)
			{
				m_languageIndex = static_cast<int>(i);
				break;
			}
		}

		if (m_languageIndex == 0)
		{
			const std::string currentCode = Localization::getInstance().getCurrentLanguage();
			if (currentCode == steamCode)
			{
				m_languageIndex = 0;
			}
			else
			{
				for (size_t i = 0; i < m_languageOptions.size(); ++i)
				{
					if (m_languageOptions[i].second == currentCode)
					{
						m_languageIndex = static_cast<int>(i);
						break;
					}
				}

				if (m_languageIndex == 0 && m_languageOptions.size() > 1)
					m_languageIndex = 1;
			}
		}
	}

	m_languageIndex = Clamp<int>(m_languageIndex, 0, static_cast<int>(m_languageOptions.size()) - 1);

	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	const float labelY = screenSize.y * 0.35f;
	m_languageLabel = std::make_shared<Text>(
		UIPosition(float2(screenSize.x * 0.5f, labelY), float2(360.0f, 32.0f), HorAlign::Center, VerAlign::Center),
		m_titleTextFormat,
		Localization::getWString(L"ui.settings.language"));

	constexpr float languageListWidth = 360.0f;
	constexpr float languageListHeight = 400.0f;
	const float listTop = labelY + 38.0f;

	m_languageList = std::make_shared<ScrollableList>(
		UIPosition(float2(screenSize.x * 0.5f, listTop), float2(languageListWidth, languageListHeight), HorAlign::Center, VerAlign::Top));
	m_languageList->setItemPadding(12.0f);
	m_languageList->setEdgePadding(12.0f, 36.0f, 12.0f, 12.0f);

	constexpr float languageItemHeight = 48.0f;
	for (const auto& option : m_languageOptions)
	{
		auto languageButton = std::make_shared<Button>(
			UIPosition(float2(), float2(languageListWidth - 48.0f, languageItemHeight), HorAlign::Left, VerAlign::Top),
			m_dropDownBodyFormat,
			option.first,
			18.0f);
		languageButton->displayTextDropShadow(false);
		languageButton->displayRoundedButtonCorners(false);
		languageButton->setScalable(false);
		languageButton->setButtonColor(Color(0x6b3e75, 0.35f), Color(0x905ea9, 0.6f), Color(0x45293f, 0.8f));
		languageButton->setButtonOutlineColor(Color(0x000000, 0.0f), Color(0x000000, 0.0f), Color(0x000000, 0.0f));
		m_languageList->addItem(languageButton);
	}

	m_languageList->setSelectedIndex(m_languageIndex);
}

void SettingsUIState::buildAudioControls()
{
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	float currentMasterVolume = AudioController::getInstance()->getMasterVolume() * 100.0f;
	float currentMusicVolume = AudioController::getInstance()->getMusicVolume() * 100.0f;
	float currentEffectVolume = AudioController::getInstance()->getEffectsVolume() * 100.0f;

	m_masterVolumeSlider = std::make_shared<Slider>(
		UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.4f), float2(150.0f, 15.0f), HorAlign::Center, VerAlign::Center),
		m_titleTextFormat,
		m_sliderBodyFormat,
		Localization::getWString(L"ui.settings.master_volume"),
		0.0f,
		100.0f,
		currentMasterVolume,
		200.0f);

	m_musicVolumeSlider = std::make_shared<Slider>(
		UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.5f), float2(150.0f, 15.0f), HorAlign::Center, VerAlign::Center),
		m_titleTextFormat,
		m_sliderBodyFormat,
		Localization::getWString(L"ui.settings.music_volume"),
		0.0f,
		100.0f,
		currentMusicVolume,
		200.0f);

	m_effectVolumeSlider = std::make_shared<Slider>(
		UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.6f), float2(150.0f, 15.0f), HorAlign::Center, VerAlign::Center),
		m_titleTextFormat,
		m_sliderBodyFormat,
		Localization::getWString(L"ui.settings.effects_volume"),
		0.0f,
		100.0f,
		currentEffectVolume,
		200.0f);
}

void SettingsUIState::buildControlsTabControls()
{
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	float currentMouseSensitivity = IO::get()->getMouseSensitivity() * 100.0f;
	float currentControllerSensitivity = GP::getInstance()->getControllerSensitivity() * 100.0f;
	float currentVibrationIntensity = GP::getInstance()->getVibrationIntensity() * 100.0f;

	m_mouseSensitivitySlider = std::make_shared<Slider>(
		UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.4f), float2(150.0f, 15.0f), HorAlign::Center, VerAlign::Center),
		m_titleTextFormat,
		m_sliderBodyFormat,
		Localization::getWString(L"ui.settings.mouse_sensitivity"),
		20.0f,
		200.0f,
		currentMouseSensitivity,
		220.0f);

	m_controllerSensitivitySlider = std::make_shared<Slider>(
		UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.5f), float2(150.0f, 15.0f), HorAlign::Center, VerAlign::Center),
		m_titleTextFormat,
		m_sliderBodyFormat,
		Localization::getWString(L"ui.settings.controller_sensitivity"),
		20.0f,
		200.0f,
		currentControllerSensitivity,
		220.0f);

	m_vibrationSlider = std::make_shared<Slider>(
		UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.6f), float2(150.0f, 15.0f), HorAlign::Center, VerAlign::Center),
		m_titleTextFormat,
		m_sliderBodyFormat,
		Localization::getWString(L"ui.settings.vibration"),
		0.0f,
		100.0f,
		currentVibrationIntensity,
		220.0f);

	m_mapButton = std::make_shared<Button>(
		UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.7f), float2(300.0f, 45.0f), HorAlign::Center, VerAlign::Center),
		m_mapButtonFormat,
		Localization::getWString(L"ui.settings.customize_controls"),
		10.0f);
}

void SettingsUIState::buildVideoControls()
{
	Graphics* g = Graphics::getInstance();
	float2 screenSize = float2((float)g->getScreenSize().x, (float)g->getScreenSize().y);

	m_showResolutionSetting = (g->getScreenMode() == ScreenMode::Screen_Windowed || g->getScreenMode() == ScreenMode::Screen_Fullscreen);

	float currentFov = g->getCamera(2).projectionProperties().m_fieldOfView * 180.0f / 3.14159f;
	m_fovSlider = std::make_shared<Slider>(
		UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.35f), float2(150.0f, 15.0f), HorAlign::Center, VerAlign::Center),
		m_titleTextFormat,
		m_sliderBodyFormat,
		L"FOV",
		60.0f,
		90.0f,
		currentFov,
		200.0f);

	m_fpsBox = std::make_shared<Checkbox>(
		UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.4f), float2(25.0f, 25.0f), HorAlign::Center, VerAlign::Center),
		m_titleTextFormat,
		Localization::getWString(L"ui.settings.show_fps"),
		200.0f);
	m_fpsBox->setCheckedStatus(Settings::getShowFpsText());

	m_fxaaBox = std::make_shared<Checkbox>(
		UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.45f), float2(25.0f, 25.0f), HorAlign::Center, VerAlign::Center),
		m_titleTextFormat,
		L"FXAA",
		200.0f);
	m_fxaaBox->setCheckedStatus(g->getFxaaEnabled());

	m_vsyncBox = std::make_shared<Checkbox>(
		UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.5f), float2(25.0f, 25.0f), HorAlign::Center, VerAlign::Center),
		m_titleTextFormat,
		L"V-Sync",
		200.0f);
	m_vsyncBox->setCheckedStatus(g->getVsyncEnabled());

	m_bloomBox = std::make_shared<Checkbox>(
		UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.55f), float2(25.0f, 25.0f), HorAlign::Center, VerAlign::Center),
		m_titleTextFormat,
		L"Bloom",
		200.0f);
	m_bloomBox->setCheckedStatus(g->getBloomEnabled());

	m_volLightBox = std::make_shared<Checkbox>(
		UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.6f), float2(25.0f, 25.0f), HorAlign::Center, VerAlign::Center),
		m_titleTextFormat,
		L"Volumetric light",
		200.0f);
	m_volLightBox->setCheckedStatus(g->getVolymetricLight());

	constexpr float listHeight = 37.0f;

	m_ssaoList = std::make_shared<DropDownSelection>(
		UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.65f), float2(150.0f, listHeight), HorAlign::Center, VerAlign::Center),
		m_titleTextFormat,
		m_dropDownBodyFormat,
		L"SSAO",
		Localization::getWString(L"ui.common.off"),
		130.0f);
	m_ssaoList->addDropDownOption(Localization::getWString(L"ui.common.low"), m_dropDownBodyFormat);
	m_ssaoList->addDropDownOption(Localization::getWString(L"ui.common.high"), m_dropDownBodyFormat);
	m_ssaoList->setSelectedOption(g->getSSAOquality());

	m_screenModeList = std::make_shared<DropDownSelection>(
		UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.7f), float2(150.0f, listHeight), HorAlign::Center, VerAlign::Center),
		m_titleTextFormat,
		m_dropDownBodyFormat,
		Localization::getWString(L"ui.settings.display_mode"),
		Localization::getWString(L"ui.settings.windowed"),
		130.0f);
	m_screenModeList->addDropDownOption(Localization::getWString(L"ui.settings.borderless_fullscreen"), m_dropDownBodyFormat);
	m_screenModeList->addDropDownOption(Localization::getWString(L"ui.settings.fullscreen"), m_dropDownBodyFormat);

	if (g->getScreenMode() == ScreenMode::Screen_Windowed)
		m_screenModeList->setSelectedOption(Localization::getWString(L"ui.settings.windowed"));
	else if (g->getScreenMode() == ScreenMode::Screen_Borderless)
		m_screenModeList->setSelectedOption(Localization::getWString(L"ui.settings.borderless_fullscreen"));
	else if (g->getScreenMode() == ScreenMode::Screen_Fullscreen)
		m_screenModeList->setSelectedOption(Localization::getWString(L"ui.settings.fullscreen"));

	m_resolutionList = std::make_shared<DropDownSelection>(
		UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.75f), float2(150.0f, listHeight), HorAlign::Center, VerAlign::Center),
		m_titleTextFormat,
		m_dropDownBodyFormat,
		Localization::getWString(L"ui.settings.resolution"),
		L"1280x720",
		130.0f);
	m_resolutionList->addDropDownOption(L"1920x1080", m_dropDownBodyFormat);
	m_resolutionList->addDropDownOption(L"2560x1440", m_dropDownBodyFormat);
	m_resolutionList->addDropDownOption(L"3840x2160", m_dropDownBodyFormat);

	m_windowWidth = g->getScreenSize().x;
	m_windowHeight = g->getScreenSize().y;
	setCurrentResolution();

	m_mossQualityList = std::make_shared<DropDownSelection>(
		UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.8f), float2(150.0f, listHeight), HorAlign::Center, VerAlign::Center),
		m_titleTextFormat,
		m_dropDownBodyFormat,
		Localization::getWString(L"ui.settings.moss_quality"),
		Localization::getWString(L"ui.common.high"),
		130.0f);
	m_mossQualityList->addDropDownOption(Localization::getWString(L"ui.common.medium"), m_dropDownBodyFormat);
	m_mossQualityList->addDropDownOption(Localization::getWString(L"ui.common.low"), m_dropDownBodyFormat);
	m_mossQualityList->addDropDownOption(Localization::getWString(L"ui.common.minimal"), m_dropDownBodyFormat);
	m_mossQualityList->addDropDownOption(Localization::getWString(L"ui.common.none"), m_dropDownBodyFormat);
	setCurrentMossQuality();
}

void SettingsUIState::refreshLocalization()
{
	buildLanguageControls();
	buildAudioControls();
	buildControlsTabControls();
	buildVideoControls();
	applyLocalizationToStaticText();
}
void SettingsUIState::updateVideoTab()
{
	Graphics* g = Graphics::getInstance();

	if (!m_fovSlider || !m_ssaoList || !m_screenModeList || !m_resolutionList || !m_mossQualityList)
		return;

	m_showResolutionSetting = (Graphics::getInstance()->getScreenMode() == ScreenMode::Screen_Windowed || Graphics::getInstance()->getScreenMode() == ScreenMode::Screen_Fullscreen);

	if (m_ssaoList->renderingDropdown())
	{
		if (m_ssaoList->checkMouseClick())
		{
			auto option = m_ssaoList->getSelectedTextOption();
			if (option == Localization::getWString(L"ui.common.off"))
				g->setSSAOquality(Localization::getWString(L"ui.common.off"));
			else if (option == Localization::getWString(L"ui.common.low"))
				g->setSSAOquality(Localization::getWString(L"ui.common.low"));
			else if (option == Localization::getWString(L"ui.common.high"))
				g->setSSAOquality(Localization::getWString(L"ui.common.high"));
		}
	}
	else if (m_screenModeList->renderingDropdown())
	{
		if (m_screenModeList->checkMouseClick())
		{
			updateScreenMode();
		}
	}
	else if (m_resolutionList->renderingDropdown())
	{
		if (m_showResolutionSetting && m_resolutionList->checkMouseClick())
		{
			updateResolution();
		}
	}
	else if (m_mossQualityList->renderingDropdown())
	{
		if (m_mossQualityList->checkMouseClick())
		{
			updateMossQuality();
		}
	}
	else
	{
		if (m_groupMatchmakingWidget->backButtonPressed() || Controls::controlReleased(Controls::BACK))
		{
			Settings::saveAllSettingsJson();
			pop_one(false);
		}

		if (m_resetButton->checkMouseClick())
		{
			g->setFov(72.0f);
			m_fovSlider->setCurrentValue(72.0f);
			Settings::setShowFpsText(false);
			m_fpsBox->setCheckedStatus(false);
			g->setFxaaEnabled(true);
			m_fxaaBox->setCheckedStatus(true);
			g->setBloomEnabled(true);
			m_bloomBox->setCheckedStatus(true);
			g->setVolymetricLight(true);
			m_volLightBox->setCheckedStatus(true);
			g->setVsyncEnabled(true);
			m_vsyncBox->setCheckedStatus(true);
			g->setSSAOquality(Localization::getWString(L"ui.common.high"));
			m_ssaoList->setSelectedOption(Localization::getWString(L"ui.common.high"));

			m_mossQualityList->setSelectedOption(Localization::getWString(L"ui.common.high"));
		}

		/*if (Network::getInstance()->getGameConnectionType() == GameConnectionType::Offline && m_benchmarkButton->checkMouseClick())
		{
			Settings::saveAllSettingsJson();
			pop_one(false);

			BenchmarkEvent be;
			be.dispatch();
		}*/

		if (m_fovSlider->checkMouseHold())
		{
			g->setFov(m_fovSlider->getSliderValue(), 2);
		}

		if (m_fpsBox->checkIfMouseChecked())
		{
			Settings::setShowFpsText(true);
		}
		else if (m_fpsBox->checkIfMouseUnchecked())
		{
			Settings::setShowFpsText(false);
		}

		if (m_fxaaBox->checkIfMouseChecked())
		{
			g->setFxaaEnabled(true);
		}
		else if (m_fxaaBox->checkIfMouseUnchecked())
		{
			g->setFxaaEnabled(false);
		}

		if (m_bloomBox->checkIfMouseChecked())
		{
			g->setBloomEnabled(true);
		}
		else if (m_bloomBox->checkIfMouseUnchecked())
		{
			g->setBloomEnabled(false);
		}

		if (m_volLightBox->checkIfMouseChecked())
		{
			g->setVolymetricLight(true);
		}
		else if (m_volLightBox->checkIfMouseUnchecked())
		{
			g->setVolymetricLight(false);
		}

		if (m_vsyncBox->checkIfMouseChecked())
		{
			g->setVsyncEnabled(true);
		}
		else if (m_vsyncBox->checkIfMouseUnchecked())
		{
			g->setVsyncEnabled(false);
		}

		if (m_ssaoList->checkMouseClick())
		{
			auto option = m_ssaoList->getSelectedTextOption();
			if (option == Localization::getWString(L"ui.common.off"))
				g->setSSAOquality(Localization::getWString(L"ui.common.off"));
			else if (option == Localization::getWString(L"ui.common.low"))
				g->setSSAOquality(Localization::getWString(L"ui.common.low"));
			else if (option == Localization::getWString(L"ui.common.high"))
				g->setSSAOquality(Localization::getWString(L"ui.common.high"));
		}

		if (m_screenModeList->checkMouseClick())
		{
			updateScreenMode();
		}

		if (m_showResolutionSetting && m_resolutionList->checkMouseClick())
		{
			updateResolution();
		}

		if (m_mossQualityList->checkMouseClick())
		{
			updateMossQuality();
		}
	}
}

void SettingsUIState::updateAudioTab()
{
	m_masterVolumeSlider->checkMouseHold();
	AudioController::getInstance()->setMasterVolume(m_masterVolumeSlider->getSliderValue() / 100.0f);
	m_musicVolumeSlider->checkMouseHold();
	AudioController::getInstance()->setMusicVolume(m_musicVolumeSlider->getSliderValue() / 100.0f);
	m_effectVolumeSlider->checkMouseHold();
	AudioController::getInstance()->setEffectsVolume(m_effectVolumeSlider->getSliderValue() / 100.0f);

	if (m_groupMatchmakingWidget->backButtonPressed() || Controls::controlReleased(Controls::BACK))
	{
		Settings::saveAllSettingsJson();
		pop_one(false);
	}

	if (m_resetButton->checkMouseClick())
	{
		AudioController::getInstance()->setMasterVolume(0.5f);
		m_masterVolumeSlider->setCurrentValue(50.0f);
		AudioController::getInstance()->setMusicVolume(0.2f);
		m_musicVolumeSlider->setCurrentValue(20.0f);
		AudioController::getInstance()->setEffectsVolume(1.0f);
		m_effectVolumeSlider->setCurrentValue(100.0f);
	}
}

void SettingsUIState::updateControlsTab()
{
	if (m_mouseSensitivitySlider->checkMouseHold())
	{
		IO::get()->setMouseSensitivity(m_mouseSensitivitySlider->getSliderValue() / 100.0f);
	}
	else if (m_controllerSensitivitySlider->checkMouseHold())
	{
		GP::getInstance()->setControllerSensitivity(m_controllerSensitivitySlider->getSliderValue() / 100.0f);
	}
	else if (m_vibrationSlider->checkMouseHold())
	{
		GP::getInstance()->setVibrationIntensity(m_vibrationSlider->getSliderValue() / 100.0f);
	}
	else if (m_mapButton->checkMouseClick())
	{
		push<RemapUIState>();
	}
	if (m_groupMatchmakingWidget->backButtonPressed() || Controls::controlReleased(Controls::BACK))
	{
		Settings::saveAllSettingsJson();
		pop_one(false);
	}

	if (m_resetButton->checkMouseClick())
	{
		IO::get()->setMouseSensitivity(1.0f);
		m_mouseSensitivitySlider->setCurrentValue(100.0f);
		GP::getInstance()->setControllerSensitivity(1.0f);
		m_controllerSensitivitySlider->setCurrentValue(100.0f);
		GP::getInstance()->setVibrationIntensity(0.8f);
		m_vibrationSlider->setCurrentValue(80.0f);
	}
}

void SettingsUIState::updateLanguageTab()
{
	if (m_groupMatchmakingWidget->backButtonPressed() || Controls::controlReleased(Controls::BACK))
	{
		Settings::saveAllSettingsJson();
		pop_one(false);
		return;
	}

	if (!m_languageList)
		return;

	int previousSelection = m_languageList->getSelectedIndex();
	m_languageList->updateInteraction();
	int newSelection = m_languageList->getSelectedIndex();

	if (newSelection != previousSelection && newSelection >= 0)
	{
		applyLanguageSelection(newSelection);
		return;
	}
	else if (newSelection == -1 && m_languageIndex >= 0)
	{
		m_languageList->setSelectedIndex(m_languageIndex);
	}
}

void SettingsUIState::setCurrentResolution()
{
	if (m_windowWidth == 1280 && m_windowHeight == 720)
		m_resolutionList->setSelectedOption(L"1280x720");
	else if (m_windowWidth == 1920 && m_windowHeight == 1080)
		m_resolutionList->setSelectedOption(L"1920x1080");
	else if (m_windowWidth == 2560 && m_windowHeight == 1440)
		m_resolutionList->setSelectedOption(L"2560x1440");
	else if (m_windowWidth == 3840 && m_windowHeight == 2160)
		m_resolutionList->setSelectedOption(L"3840x2160");
}

void SettingsUIState::setCurrentMossQuality()
{
	using MQ = MossQualityChangedEvent::MossQualitySetting;

	switch (Graphics::getInstance()->getMossQuality())
	{
	case MQ::high:
		m_mossQualityList->setSelectedOption(Localization::getWString(L"ui.common.high"));
		break;
	case MQ::medium:
		m_mossQualityList->setSelectedOption(Localization::getWString(L"ui.common.medium"));
		break;
	case MQ::low:
		m_mossQualityList->setSelectedOption(Localization::getWString(L"ui.common.low"));
		break;
	case MQ::basic:
		m_mossQualityList->setSelectedOption(Localization::getWString(L"ui.common.minimal"));
		break;
	case MQ::none:
		m_mossQualityList->setSelectedOption(Localization::getWString(L"ui.common.none"));
		break;
	default:
		ErrorLogger::logWarning("Wrong moss setting");
		break;
	}
}

void SettingsUIState::createResizeEvent(UINT width, UINT height)
{
	m_windowWidth = width;
	m_windowHeight = height;

	WinResizeEvent resizeEvent;
	resizeEvent.width = m_windowWidth;
	resizeEvent.height = m_windowHeight;
	resizeEvent.dispatch();
}

void SettingsUIState::updateScreenMode()
{
	if (m_screenModeList->getSelectedTextOption() == Localization::getWString(L"ui.settings.fullscreen"))
	{
		WinModeEvent event;
		event.width = m_windowWidth;
		event.height = m_windowHeight;
		event.mode = ScreenMode::Screen_Fullscreen;
		event.dispatch();
	}
	else if (m_screenModeList->getSelectedTextOption() == Localization::getWString(L"ui.settings.borderless_fullscreen"))
	{
		RECT desktop;
		HWND hDesktop = GetDesktopWindow();
		GetWindowRect(hDesktop, &desktop);
		m_windowWidth = desktop.right;
		m_windowHeight = desktop.bottom;

		WinModeEvent event;
		event.width = desktop.right;
		event.height = desktop.bottom;
		event.mode = ScreenMode::Screen_Borderless;
		event.dispatch();
	}
	else if (m_screenModeList->getSelectedTextOption() == Localization::getWString(L"ui.settings.windowed"))
	{
		WinModeEvent event;
		event.width = m_windowWidth;
		event.height = m_windowHeight;
		event.mode = ScreenMode::Screen_Windowed;
		event.dispatch();
	}
	setCurrentResolution();
}

void SettingsUIState::updateResolution()
{
	if (m_resolutionList->getSelectedTextOption() == L"1280x720")
		createResizeEvent(1280, 720);
	else if (m_resolutionList->getSelectedTextOption() == L"1920x1080")
		createResizeEvent(1920, 1080);
	else if (m_resolutionList->getSelectedTextOption() == L"2560x1440")
		createResizeEvent(2560, 1440);
	else if (m_resolutionList->getSelectedTextOption() == L"3840x2160")
		createResizeEvent(3840, 2160);
}

void SettingsUIState::updateMossQuality()
{
	using MQ = MossQualityChangedEvent::MossQualitySetting;
	auto setting = m_mossQualityList->getSelectedTextOption();
	auto send = [](MQ mossQuality) { Graphics::getInstance()->setMossQuality(mossQuality); };

	if (setting == Localization::getWString(L"ui.common.high"))
		send(MQ::high);
	else if (setting == Localization::getWString(L"ui.common.medium"))
		send(MQ::medium);
	else if (setting == Localization::getWString(L"ui.common.low"))
		send(MQ::low);
	else if (setting == Localization::getWString(L"ui.common.minimal"))
		send(MQ::basic);
	else if (setting == Localization::getWString(L"ui.common.none"))
		send(MQ::none);
}

void SettingsUIState::applyLanguageSelection(int selectedIndex)
{
	if (selectedIndex < 0 || selectedIndex >= static_cast<int>(m_languageOptions.size()))
		return;

	m_languageIndex = selectedIndex;
	const auto& selection = m_languageOptions[m_languageIndex];
	const std::string& code = selection.second;

	if (code == "STEAM")
	{
		Settings::setPreferredLanguageCode("STEAM");
		Localization::getInstance().setLanguage(getSteamLanguageCodeOrDefault());
	}
	else
	{
		Settings::setPreferredLanguageCode(code);
		Localization::getInstance().setLanguage(code);
	}

	refreshLocalization();
}

void SettingsUIState::onEvent(const Event* e)
{
	EventID id = e->getID();
	if (LocalizationChangedEvent::getEventID() == id)
	{
		refreshLocalization();
		return;
	}
	if (LobbyCountdownStartedEvent::getEventID() == id)
		m_leaveState = true;
}

SettingsUIState::SettingsUIState() : StateItem("SettingsUIState")
{
	EventListener::attach<LobbyCountdownStartedEvent>();
	EventListener::attach<LocalizationChangedEvent>();
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	m_settings = std::make_shared<SettingsUI>();
	m_settings->setIsRootParent();

	m_UIRoot= std::make_shared<UIGroup>();
	m_UIRoot->setIsRootParent();

	m_groupMatchmakingWidget = std::make_shared<GroupMatchmakingWidget>();
	m_groupMatchmakingWidget->setSettingsButtonVisibility(false);
	m_groupMatchmakingWidget->setIsRootParent();

	//Create text formats
	m_buttonTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 30.0f);
	m_mainTitleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 60.0f);
	m_titleTextFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 18.0f);
	m_sliderBodyFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 14.0f);
	m_dropDownBodyFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 16.0f);
	m_mapButtonFormat = std::make_shared<TextFormat>(UIFonts::GameUI::General(), 24.0f);

	m_titleTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	m_dropDownBodyFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_title = std::make_shared<Text>(UIPosition(float2(screenSize.x * 0.5f, screenSize.y * 0.3f), float2(1000.0f, 150.0f), HorAlign::Center, VerAlign::Center), m_mainTitleTextFormat, Localization::getWString(L"ui.common.settings"));
	m_resetButton = std::make_shared<Button>(UIPosition(float2(250.0f, screenSize.y - 150.0f), float2(150.0f, 45.0f), HorAlign::Left, VerAlign::Bottom), m_buttonTextFormat, Localization::getWString(L"ui.common.reset"), 10.0f);
	m_benchmarkButton = std::make_shared<Button>(UIPosition(float2(screenSize.x - 50.0f, screenSize.y - 50.0f), float2(200.0f, 45.0f), HorAlign::Right, VerAlign::Bottom), m_buttonTextFormat, Localization::getWString(L"ui.settings.benchmark"), 10.0f);


	//Tab buttons
	m_videoButton = std::make_shared<Button>(UIPosition(float2(screenSize.x * 0.3f, screenSize.y * 0.4f), float2(200.0f, 45.0f), HorAlign::Center, VerAlign::Center), m_buttonTextFormat, Localization::getWString(L"ui.settings.video"), 10.0f);
	m_audioButton = std::make_shared<Button>(UIPosition(float2(screenSize.x * 0.3f, screenSize.y * 0.5f), float2(200.0f, 45.0f), HorAlign::Center, VerAlign::Center), m_buttonTextFormat, Localization::getWString(L"ui.settings.audio"), 10.0f);
	m_controlsButton = std::make_shared<Button>(UIPosition(float2(screenSize.x * 0.3f, screenSize.y * 0.6f), float2(200.0f, 45.0f), HorAlign::Center, VerAlign::Center), m_buttonTextFormat, Localization::getWString(L"ui.settings.controls"), 10.0f);
	m_languageTabButton = std::make_shared<Button>(UIPosition(float2(screenSize.x * 0.3f, screenSize.y * 0.7f), float2(200.0f, 45.0f), HorAlign::Center, VerAlign::Center), m_buttonTextFormat, Localization::getWString(L"ui.settings.language"), 10.0f);

	m_buttonBackground = std::make_shared<PlainSquare>(m_videoButton->getUIPosition());
	m_buttonBackground->setRoundness(4.0f);
	m_buttonBackground->setOpacity(0.0f);
	m_buttonBackground->setOutlineRender(true);

	refreshLocalization();
}

void SettingsUIState::init()
{
}

void SettingsUIState::destruct()
{
}

void SettingsUIState::update(float dt)
{
	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);
	m_settings->update(dt);
	m_groupMatchmakingWidget->update(dt);
	CommonMenuFoundation::update(dt);

	if (m_videoButton->checkMouseClick())
	{
		m_currentTab = VIDEO;
		m_buttonBackground->setUIPosition(m_videoButton->getUIPosition());
		//m_buttonBackground->setUIPosition(UIPosition(float2(screenSize.x * 0.4f, screenSize.y * 0.4f), float2(202.0f, 47.0f), HorAlign::Center, VerAlign::Center));
	}
	else if (m_audioButton->checkMouseClick())
	{
		m_currentTab = AUDIO;
		m_buttonBackground->setUIPosition(m_audioButton->getUIPosition());
		//m_buttonBackground->setUIPosition(UIPosition(float2(screenSize.x * 0.4f, screenSize.y * 0.5f), float2(202.0f, 47.0f), HorAlign::Center, VerAlign::Center));
	}
	else if (m_controlsButton->checkMouseClick())
	{
		m_currentTab = CONTROLS;
		m_buttonBackground->setUIPosition(m_controlsButton->getUIPosition());
		//m_buttonBackground->setUIPosition(UIPosition(float2(screenSize.x * 0.4f, screenSize.y * 0.6f), float2(202.0f, 47.0f), HorAlign::Center, VerAlign::Center));
	}
	else if (m_languageTabButton && m_languageTabButton->checkMouseClick())
	{
		m_currentTab = LANGUAGE;
		m_buttonBackground->setUIPosition(m_languageTabButton->getUIPosition());
	}

	switch (m_currentTab)
	{
	case VIDEO:
		updateVideoTab();
		break;
	case AUDIO:
		updateAudioTab();
		break;
	case CONTROLS:
		updateControlsTab();
		break;
	case LANGUAGE:
		updateLanguageTab();
		break;
	default:
		break;
	}

	if (m_leaveState) {
		Settings::saveAllSettingsJson();
		pop_one(false);
	}
}

void SettingsUIState::draw()
{
}

void SettingsUIState::drawUI()
{
	Graphics2D::BeginDraw();

	CommonMenuFoundation::drawUI_background();
	m_buttonBackground->render();

	m_settings->render();
	
	m_title->render();
	m_resetButton->render();

	m_videoButton->render();
	m_audioButton->render();
	m_controlsButton->render();
	if (m_languageTabButton)
		m_languageTabButton->render();

	switch (m_currentTab)
	{
	case VIDEO:
		/*if (Network::getInstance()->getGameConnectionType() == GameConnectionType::Offline)
			m_benchmarkButton->render();*/

		m_fovSlider->render();

		m_fpsBox->render();
		m_fxaaBox->render();
		m_bloomBox->render();
		m_volLightBox->render();
		m_vsyncBox->render();

		// lists are rendered bottom to top, to prevent blocking lists open above
		m_mossQualityList->render();
		if (m_showResolutionSetting)
			m_resolutionList->render();
		m_screenModeList->render();
		m_ssaoList->render();

		break;
	case AUDIO:
		m_masterVolumeSlider->render();
		m_musicVolumeSlider->render();
		m_effectVolumeSlider->render();

		break;
	case CONTROLS:
		m_mouseSensitivitySlider->render();
		m_controllerSensitivitySlider->render();
		m_vibrationSlider->render();
		m_mapButton->render();

		break;
	case LANGUAGE:
		if (m_languageLabel)
			m_languageLabel->render();
		if (m_languageList)
			m_languageList->render();
		break;
	default:
		break;
	}
	m_groupMatchmakingWidget->render();
	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void SettingsUIState::play()
{
	// For specific scenario when in lobby and returning from button remap state because countdown started.
	LobbyManager& lobbyManager = Network::getInstance()->getLobbyManager();
	I_LobbyMatchCom& lobbyCom = lobbyManager.getLobby();
	if (lobbyCom.getLobbyState() == LobbyState::Countdown)
		m_leaveState = true;
}

void SettingsUIState::pause()
{
}

void SettingsUIState::restart()
{
}
