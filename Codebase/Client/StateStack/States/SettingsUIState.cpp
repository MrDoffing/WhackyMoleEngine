#include "pch.h"
#include "SettingsUIState.h"
#include "AudioController.h"
#include "Client.h"
#include "GamePadHandler.h"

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
	RECT desktop;
	HWND hDesktop;

	if (m_screenModeList->getSelectedTextOption() == L"Fullscreen")
	{
		m_windowed = false;

		hDesktop = GetDesktopWindow();
		GetWindowRect(hDesktop, &desktop);
		createResizeEvent(desktop.right, desktop.bottom);

		WinModeFullscreenEvent event;
		event.dispatch();
	}
	else if (m_screenModeList->getSelectedTextOption() == L"Borderless")
	{
		m_windowed = false;

		hDesktop = GetDesktopWindow();
		GetWindowRect(hDesktop, &desktop);
		m_windowWidth = desktop.right;
		m_windowHeight = desktop.bottom;

		WinModeBorderlessEvent event;
		event.dispatch();
	}
	else if (m_screenModeList->getSelectedTextOption() == L"Windowed")
	{
		m_windowed = true;

		setCurrentResolution();
		createResizeEvent(m_windowWidth, m_windowHeight);

		WinModeWindowedEvent event;
		event.dispatch();
	}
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

SettingsUIState::SettingsUIState() : StateItem("SettingsUIState")
{
	//Create text formats
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> mainTitleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 60.0f);
	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 18.0f);
	std::shared_ptr<TextFormat> sliderBodyFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 14.0f);
	std::shared_ptr<TextFormat> dropDownBodyFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 16.0f);

	m_title = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y1, 1000.0f, 150.0f, GRID_POSITION_TYPE::CENTER), mainTitleTextFormat, L"Settings");
	m_backButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y20, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"BACK", 10.0f);

	//Get current volumes and create sliders
	float currentMasterVolume = AudioController::getInstance()->getMasterVolume() * 100.0f;
	float currentMusicVolume = AudioController::getInstance()->getMusicVolume() * 100.0f;
	float currentEffectVolume = AudioController::getInstance()->getEffectsVolume() * 100.0f;
	m_masterVolumeSlider = std::make_unique<Slider>(GridPosition(GRID_X::X10, GRID_Y::Y2, 150.0f, 15.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, sliderBodyFormat, L"Master Volume", 0.0f, 100.0f, currentMasterVolume, 200.0f);
	m_musicVolumeSlider = std::make_unique<Slider>(GridPosition(GRID_X::X10, GRID_Y::Y4, 150.0f, 15.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, sliderBodyFormat, L"Music Volume", 0.0f, 100.0f, currentMusicVolume, 200.0f);
	m_effectVolumeSlider = std::make_unique<Slider>(GridPosition(GRID_X::X10, GRID_Y::Y6, 150.0f, 15.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, sliderBodyFormat, L"Effects Volume", 0.0f, 100.0f, currentEffectVolume, 200.0f);

	//Get current v-sync state and create checkbox
	m_vsyncBox = std::make_unique<Checkbox>(GridPosition(GRID_X::X10, GRID_Y::Y9, 25.0f, 25.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"V-sync", 150.0f);
	m_vsyncBox->setCheckedStatus(Graphics::getInstance()->getVsyncEnabled());

	//Get current bloom state and create checkbox
	m_bloomBox = std::make_unique<Checkbox>(GridPosition(GRID_X::X10, GRID_Y::Y11, 25.0f, 25.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"Bloom", 150.0f);
	m_bloomBox->setCheckedStatus(Graphics::getInstance()->getBloomEnabled());

	//Create list of SSAO options and set current option
	m_ssaoList = std::make_unique<DropDownSelection>(GridPosition(GRID_X::X10, GRID_Y::Y13, 100.0f, 25.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, dropDownBodyFormat, L"SSAO", L"OFF", 150.0f);
	m_ssaoList->addDropDownOption(L"LOW", dropDownBodyFormat);
	m_ssaoList->addDropDownOption(L"HIGH", dropDownBodyFormat);
	m_ssaoList->setSelectedOption(Graphics::getInstance()->getSSAOquality());

	//Create list of display modes
	m_screenModeList = std::make_unique<DropDownSelection>(GridPosition(GRID_X::X10, GRID_Y::Y15, 150.0f, 25.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, dropDownBodyFormat, L"Display mode", L"Windowed", 150.0f);
	m_screenModeList->addDropDownOption(L"Borderless", dropDownBodyFormat);
	m_screenModeList->addDropDownOption(L"Fullscreen", dropDownBodyFormat);

	//Get current display mode
	if (Graphics::getInstance()->getScreenMode() == ScreenMode::Screen_Windowed)
	{
		m_windowed = true;
		m_screenModeList->setSelectedOption(L"Windowed");
	}
	else if (Graphics::getInstance()->getScreenMode() == ScreenMode::Screen_Borderless)
	{
		m_windowed = false;
		m_screenModeList->setSelectedOption(L"Borderless");
	}
	else if (Graphics::getInstance()->getScreenMode() == ScreenMode::Screen_Fullscreen)
	{
		m_windowed = false;
		m_screenModeList->setSelectedOption(L"Fullscreen");
	}

	//Create list of common resolutions
	m_resolutionList = std::make_unique<DropDownSelection>(GridPosition(GRID_X::X10, GRID_Y::Y17, 150.0f, 25.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, dropDownBodyFormat, L"Resolution", L"1280x720", 150.0f);
	m_resolutionList->addDropDownOption(L"1920x1080", dropDownBodyFormat);
	m_resolutionList->addDropDownOption(L"2560x1440", dropDownBodyFormat);
	m_resolutionList->addDropDownOption(L"3840x2160", dropDownBodyFormat);

	//Get current resolution and see if it matches any preset
	m_windowWidth = Graphics::getInstance()->getScreenSize().x;
	m_windowHeight = Graphics::getInstance()->getScreenSize().y;
	setCurrentResolution();
}

void SettingsUIState::init()
{
}

void SettingsUIState::update(double dt)
{
	m_background->setAbsolutePosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y);

	if (Client::getInstance()->m_matchStarted && Client::getInstance()->m_gameTimeLimit <= 1.0f)
	{
		pop_one(false);
	}

	if (m_ssaoList->renderingDropdown())
	{
		if (m_ssaoList->checkMouseClick())
		{
			Graphics::getInstance()->setSSAOquality(m_ssaoList->getSelectedTextOption());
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
		if (m_windowed && m_resolutionList->checkMouseClick())
		{
			updateResolution();
		}
	}
	else
	{
		if (m_backButton->checkMouseClick() || GP::getInstance()->gamePadPressed(GamePadButton::B))
		{
			pop_one(false);
		}
		if (m_masterVolumeSlider->checkMouseHold())
		{
			AudioController::getInstance()->setMasterVolume(m_masterVolumeSlider->getSliderValue() / 100.0f);
		}
		if (m_musicVolumeSlider->checkMouseHold())
		{
			AudioController::getInstance()->setMusicVolume(m_musicVolumeSlider->getSliderValue() / 100.0f);
		}
		if (m_effectVolumeSlider->checkMouseHold())
		{
			AudioController::getInstance()->setEffectsVolume(m_effectVolumeSlider->getSliderValue() / 100.0f);
		}

		if (m_bloomBox->checkIfMouseChecked())
		{
			Graphics::getInstance()->setBloomEnabled(true);
		}
		if (m_bloomBox->checkIfMouseUnchecked())
		{
			Graphics::getInstance()->setBloomEnabled(false);
		}

		if (m_vsyncBox->checkIfMouseChecked())
		{
			Graphics::getInstance()->setVsyncEnabled(true);
		}
		if (m_vsyncBox->checkIfMouseUnchecked())
		{
			Graphics::getInstance()->setVsyncEnabled(false);
		}

		if (m_ssaoList->checkMouseClick())
		{
			Graphics::getInstance()->setSSAOquality(m_ssaoList->getSelectedTextOption());
		}

		if (m_screenModeList->checkMouseClick())
		{
			updateScreenMode();
		}

		if (m_windowed && m_resolutionList->checkMouseClick())
		{
			updateResolution();
		}
	}
}

void SettingsUIState::draw()
{
}

void SettingsUIState::drawUI()
{
	Graphics::getInstance()->get2DdeviceContext()->BeginDraw();
	m_background->render();

	m_title->render();
	m_backButton->render();

	m_masterVolumeSlider->render();
	m_musicVolumeSlider->render();
	m_effectVolumeSlider->render();

	m_bloomBox->render();
	m_vsyncBox->render();

	if (m_windowed)
		m_resolutionList->render();
	m_screenModeList->render();
	m_ssaoList->render();

	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
	{
		m_mouse.render();
	}
	Graphics::getInstance()->get2DdeviceContext()->EndDraw();
}

void SettingsUIState::play()
{
	m_background = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"mine.png");
}

void SettingsUIState::pause()
{
	m_background.reset();
}

void SettingsUIState::restart()
{
}
