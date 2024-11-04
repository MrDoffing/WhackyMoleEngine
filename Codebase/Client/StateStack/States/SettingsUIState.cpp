#include "pch.h"
#include "SettingsUIState.h"
#include "AudioController.h"
#include "Network.h"
#include "GamePadHandler.h"
#include "Settings.h"
#include "RemapUIState.h"

void SettingsUIState::updateVideoTab()
{
	Graphics* g = Graphics::getInstance();

	m_showResolutionSetting = (Graphics::getInstance()->getScreenMode() == ScreenMode::Screen_Windowed || Graphics::getInstance()->getScreenMode() == ScreenMode::Screen_Fullscreen);

	if (m_ssaoList->renderingDropdown())
	{
		if (m_ssaoList->checkMouseClick())
		{
			g->setSSAOquality(m_ssaoList->getSelectedTextOption());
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
		if (GP::getInstance()->gamePadPressed(GamePadButton::B))
			m_backButton->setGamepadDown(true);
		if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadReleased(GamePadButton::B))
		{
			m_backButton->setGamepadDown(false);
			Settings::saveAllSettings();
			pop_one(false);
		}

		if (m_resetButton->checkMouseClick())
		{
			g->setFov(72.0f);
			m_fovSlider->setCurrentValue(72.0f);
			g->setFxaaEnabled(true);
			m_fxaaBox->setCheckedStatus(true);
			g->setBloomEnabled(true);
			m_bloomBox->setCheckedStatus(true);
			g->setVolymetricLight(true);
			m_volLightBox->setCheckedStatus(true);
			g->setVsyncEnabled(false);
			m_vsyncBox->setCheckedStatus(false);
			g->setSSAOquality(L"HIGH");
			m_ssaoList->setSelectedOption(L"HIGH");

			m_mossQualityList->setSelectedOption(L"High");
		}

		if (Network::getInstance()->getGameConnectionType() == GameConnectionType::Offline && m_benchmarkButton->checkMouseClick())
		{
			Settings::saveAllSettings();
			pop_one(false);

			BenchmarkEvent be;
			be.dispatch();
		}

		if (m_fovSlider->checkMouseHold())
		{
			g->setFov(m_fovSlider->getSliderValue());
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
			g->setSSAOquality(m_ssaoList->getSelectedTextOption());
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
	if (m_masterVolumeSlider->checkMouseHold())
	{
		AudioController::getInstance()->setMasterVolume(m_masterVolumeSlider->getSliderValue() / 100.0f);
	}
	else if (m_musicVolumeSlider->checkMouseHold())
	{
		AudioController::getInstance()->setMusicVolume(m_musicVolumeSlider->getSliderValue() / 100.0f);
	}
	else if (m_effectVolumeSlider->checkMouseHold())
	{
		AudioController::getInstance()->setEffectsVolume(m_effectVolumeSlider->getSliderValue() / 100.0f);
	}

	if (GP::getInstance()->gamePadPressed(GamePadButton::B))
		m_backButton->setGamepadDown(true);
	if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadReleased(GamePadButton::B))
	{
		m_backButton->setGamepadDown(false);
		Settings::saveAllSettings();
		pop_one(false);
	}

	if (m_resetButton->checkMouseClick())
	{
		AudioController::getInstance()->setMasterVolume(1.0f);
		m_masterVolumeSlider->setCurrentValue(100.0f);
		AudioController::getInstance()->setMusicVolume(0.5f);
		m_musicVolumeSlider->setCurrentValue(50.0f);
		AudioController::getInstance()->setEffectsVolume(0.5f);
		m_effectVolumeSlider->setCurrentValue(50.0f);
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


	if (GP::getInstance()->gamePadPressed(GamePadButton::B))
		m_backButton->setGamepadDown(true);
	if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadReleased(GamePadButton::B))
	{
		m_backButton->setGamepadDown(false);
		Settings::saveAllSettings();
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
		m_mossQualityList->setSelectedOption(L"High");
		break;
	case MQ::medium:
		m_mossQualityList->setSelectedOption(L"Medium");
		break;
	case MQ::low:
		m_mossQualityList->setSelectedOption(L"Low");
		break;
	case MQ::basic:
		m_mossQualityList->setSelectedOption(L"Basic");
		break;
	case MQ::none:
		m_mossQualityList->setSelectedOption(L"None");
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
	if (m_screenModeList->getSelectedTextOption() == L"Fullscreen")
	{
		WinModeEvent event;
		event.width = m_windowWidth;
		event.height = m_windowHeight;
		event.mode = ScreenMode::Screen_Fullscreen;
		event.dispatch();
	}
	else if (m_screenModeList->getSelectedTextOption() == L"Borderless Fullscreen")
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
	else if (m_screenModeList->getSelectedTextOption() == L"Windowed")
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

	if (setting == L"High")
		send(MQ::high);
	else if (setting == L"Medium")
		send(MQ::medium);
	else if (setting == L"Low")
		send(MQ::low);
	else if (setting == L"Basic")
		send(MQ::basic);
	else if (setting == L"None")
		send(MQ::none);
}

SettingsUIState::SettingsUIState() : StateItem("SettingsUIState")
{
	//Create text formats
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> mainTitleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 60.0f);
	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 18.0f);
	std::shared_ptr<TextFormat> sliderBodyFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 14.0f);
	std::shared_ptr<TextFormat> dropDownBodyFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 16.0f);
	std::shared_ptr<TextFormat> mapButtonFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 24.0f);

	titleTextFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
	dropDownBodyFormat->setParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

	m_buttonBackground = std::make_unique<PlainSquare>(GridPosition(GRID_X::XMIN, GRID_Y::Y6, 202.0f, 47.0f, GRID_POSITION_TYPE::CENTER));
	m_buttonBackground->setRoundness(4.0f);
	m_buttonBackground->setOpacity(0.0f);
	m_buttonBackground->setOutlineRender(true);

	m_title = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y1, 1000.0f, 150.0f, GRID_POSITION_TYPE::CENTER), mainTitleTextFormat, L"Settings");
	m_backButton = std::make_unique<Button>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 45.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonTextFormat, L"Back", 10.0f);
	m_resetButton = std::make_unique<Button>(GridPosition(GRID_X::X8, GRID_Y::Y1, 150.0f, 45.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonTextFormat, L"Reset", 10.0f);
	m_benchmarkButton = std::make_unique<Button>(GridPosition(GRID_X::X15, GRID_Y::Y1, 200.0f, 45.0f, GRID_POSITION_TYPE::BOTTOM_RIGHT), buttonTextFormat, L"Benchmark", 10.0f);

	//Tab buttons
	m_videoButton = std::make_unique<Button>(GridPosition(GRID_X::XMIN, GRID_Y::Y6, 200.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"Video", 10.0f);
	m_audioButton = std::make_unique<Button>(GridPosition(GRID_X::XMIN, GRID_Y::Y10, 200.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"Audio", 10.0f);
	m_controlsButton = std::make_unique<Button>(GridPosition(GRID_X::XMIN, GRID_Y::Y14, 200.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"Controls", 10.0f);

	/* ------ AUDIO TAB ------ */
	//Get current volumes and create audio sliders
	float currentMasterVolume = AudioController::getInstance()->getMasterVolume() * 100.0f;
	float currentMusicVolume = AudioController::getInstance()->getMusicVolume() * 100.0f;
	float currentEffectVolume = AudioController::getInstance()->getEffectsVolume() * 100.0f;
	m_masterVolumeSlider = std::make_unique<Slider>(GridPosition(GRID_X::X19, GRID_Y::Y8, 150.0f, 15.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, sliderBodyFormat, L"Master Volume", 0.0f, 100.0f, currentMasterVolume, 200.0f);
	m_musicVolumeSlider = std::make_unique<Slider>(GridPosition(GRID_X::X19, GRID_Y::Y10, 150.0f, 15.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, sliderBodyFormat, L"Music Volume", 0.0f, 100.0f, currentMusicVolume, 200.0f);
	m_effectVolumeSlider = std::make_unique<Slider>(GridPosition(GRID_X::X19, GRID_Y::Y12, 150.0f, 15.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, sliderBodyFormat, L"Effects Volume", 0.0f, 100.0f, currentEffectVolume, 200.0f);

	/* ------ CONTROLS TAB ------ */
	//Get current values and create controls sliders
	float currentMouseSensitivity = IO::get()->getMouseSensitivity() * 100.0f;
	float currentControllerSensitivity = GP::getInstance()->getControllerSensitivity() * 100.0f;
	float currentVibrationIntensity = GP::getInstance()->getVibrationIntensity() * 100.0f;
	m_mouseSensitivitySlider = std::make_unique<Slider>(GridPosition(GRID_X::X19, GRID_Y::Y8, 150.0f, 15.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, sliderBodyFormat, L"Mouse Sensitivity", 50.0f, 150.0f, currentMouseSensitivity, 220.0f);
	m_controllerSensitivitySlider = std::make_unique<Slider>(GridPosition(GRID_X::X19, GRID_Y::Y10, 150.0f, 15.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, sliderBodyFormat, L"Controller Sensitivity", 50.0f, 150.0f, currentControllerSensitivity, 220.0f);
	m_vibrationSlider = std::make_unique<Slider>(GridPosition(GRID_X::X19, GRID_Y::Y12, 150.0f, 15.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, sliderBodyFormat, L"Vibration Intenstiy", 0.0f, 100.0f, currentVibrationIntensity, 220.0f);
	m_mapButton = std::make_unique<Button>(GridPosition(GRID_X::X19, GRID_Y::Y15, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), mapButtonFormat, L"Customize Controls", 10.0f);

	/* ------ VIDEO TAB ------ */
	//Get current value and create FOV slider
	float currentFov = Graphics::getInstance()->getActiveCamera().projectionProperties().m_fieldOfView * 180.0f / 3.14159f;
	m_fovSlider = std::make_unique<Slider>(GridPosition(GRID_X::X18, GRID_Y::Y3, 150.0f, 15.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, sliderBodyFormat, L"Field of View", 60.0f, 90.0f, currentFov, 200.0f);

	//Get current FXAA state and create checkbox
	m_fxaaBox = std::make_unique<Checkbox>(GridPosition(GRID_X::X18, GRID_Y::Y6, 25.0f, 25.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"FXAA", 200.0f);
	m_fxaaBox->setCheckedStatus(Graphics::getInstance()->getFxaaEnabled());

	//Get current v-sync state and create checkbox
	m_vsyncBox = std::make_unique<Checkbox>(GridPosition(GRID_X::X18, GRID_Y::Y8, 25.0f, 25.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"V-sync", 200.0f);
	m_vsyncBox->setCheckedStatus(Graphics::getInstance()->getVsyncEnabled());

	//Get current bloom state and create checkbox
	m_bloomBox = std::make_unique<Checkbox>(GridPosition(GRID_X::X18, GRID_Y::Y10, 25.0f, 25.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"Bloom", 200.0f);
	m_bloomBox->setCheckedStatus(Graphics::getInstance()->getBloomEnabled());

	//Get current volumetric light state and create checkbox
	m_volLightBox = std::make_unique<Checkbox>(GridPosition(GRID_X::X18, GRID_Y::Y12, 25.0f, 25.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"Volumetric Light", 200.0f);
	m_volLightBox->setCheckedStatus(Graphics::getInstance()->getVolymetricLight());

	constexpr float listHeight = 37.f;
	//Create list of SSAO options and set current option
	m_ssaoList = std::make_unique<DropDownSelection>(GridPosition(GRID_X::X18, GRID_Y::Y14, 150.0f, listHeight, GRID_POSITION_TYPE::CENTER), titleTextFormat, dropDownBodyFormat, L"SSAO", L"OFF", 130.0f);
	m_ssaoList->addDropDownOption(L"LOW", dropDownBodyFormat);
	m_ssaoList->addDropDownOption(L"HIGH", dropDownBodyFormat);
	m_ssaoList->setSelectedOption(Graphics::getInstance()->getSSAOquality());

	//Create list of display modes
	m_screenModeList = std::make_unique<DropDownSelection>(GridPosition(GRID_X::X18, GRID_Y::Y16, 150.0f, listHeight, GRID_POSITION_TYPE::CENTER), titleTextFormat, dropDownBodyFormat, L"Display mode", L"Windowed", 130.0f);
	m_screenModeList->addDropDownOption(L"Borderless Fullscreen", dropDownBodyFormat);
	m_screenModeList->addDropDownOption(L"Fullscreen", dropDownBodyFormat);

	//Get current display mode
	if (Graphics::getInstance()->getScreenMode() == ScreenMode::Screen_Windowed)
		m_screenModeList->setSelectedOption(L"Windowed");
	else if (Graphics::getInstance()->getScreenMode() == ScreenMode::Screen_Borderless)
		m_screenModeList->setSelectedOption(L"Borderless Fullscreen");
	else if (Graphics::getInstance()->getScreenMode() == ScreenMode::Screen_Fullscreen)
		m_screenModeList->setSelectedOption(L"Fullscreen");

	//Create list of common resolutions
	m_resolutionList = std::make_unique<DropDownSelection>(GridPosition(GRID_X::X18, GRID_Y::Y18, 150.0f, listHeight, GRID_POSITION_TYPE::CENTER), titleTextFormat, dropDownBodyFormat, L"Resolution", L"1280x720", 130.0f);
	m_resolutionList->addDropDownOption(L"1920x1080", dropDownBodyFormat);
	m_resolutionList->addDropDownOption(L"2560x1440", dropDownBodyFormat);
	m_resolutionList->addDropDownOption(L"3840x2160", dropDownBodyFormat);

	//Get current resolution and see if it matches any preset
	m_windowWidth = Graphics::getInstance()->getScreenSize().x;
	m_windowHeight = Graphics::getInstance()->getScreenSize().y;
	setCurrentResolution();

	//Create list of moss qualities
	m_mossQualityList = std::make_unique<DropDownSelection>(GridPosition(GRID_X::X18, GRID_Y::Y20, 150.0f, listHeight, GRID_POSITION_TYPE::CENTER), titleTextFormat, dropDownBodyFormat, L"Moss Quality", L"High", 130.0f);
	m_mossQualityList->addDropDownOption(L"Medium", dropDownBodyFormat);
	m_mossQualityList->addDropDownOption(L"Low", dropDownBodyFormat);
	m_mossQualityList->addDropDownOption(L"Basic", dropDownBodyFormat);
	m_mossQualityList->addDropDownOption(L"None", dropDownBodyFormat);
	setCurrentMossQuality();
}

void SettingsUIState::init()
{
}

void SettingsUIState::update(double dt)
{
	CommonMenuFoundation::update(dt);
	if (Network::getInstance()->m_gameState == ClientGameState::inGame && Network::getInstance()->m_gameTimeLimit <= 1.0f)
	{
		pop_one(false);
	}

	if (m_videoButton->checkMouseClick())
	{
		m_currentTab = VIDEO;
		m_buttonBackground->setGridPosition(GridPosition(GRID_X::XMIN, GRID_Y::Y6, 202.0f, 47.0f, GRID_POSITION_TYPE::CENTER));
	}
	else if (m_audioButton->checkMouseClick())
	{
		m_currentTab = AUDIO;
		m_buttonBackground->setGridPosition(GridPosition(GRID_X::XMIN, GRID_Y::Y10, 202.0f, 47.0f, GRID_POSITION_TYPE::CENTER));
	}
	else if (m_controlsButton->checkMouseClick())
	{
		m_currentTab = CONTROLS;
		m_buttonBackground->setGridPosition(GridPosition(GRID_X::XMIN, GRID_Y::Y14, 202.0f, 47.0f, GRID_POSITION_TYPE::CENTER));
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
	default:
		break;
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

	m_title->render();
	m_backButton->render();
	m_resetButton->render();

	m_videoButton->render();
	m_audioButton->render();
	m_controlsButton->render();

	switch (m_currentTab)
	{
	case VIDEO:
		if (Network::getInstance()->getGameConnectionType() == GameConnectionType::Offline)
			m_benchmarkButton->render();

		m_fovSlider->render();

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
	default:
		break;
	}

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void SettingsUIState::play()
{
}

void SettingsUIState::pause()
{
}

void SettingsUIState::restart()
{
}
