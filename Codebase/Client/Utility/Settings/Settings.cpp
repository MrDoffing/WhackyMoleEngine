#include "pch.h"
#include "Settings.h"
#include "Client.h"
#include "Graphics.h"
#include "AudioController.h"
#include "GamePadHandler.h"
#include "IOHandler.h"
#include "Controls.h"

Settings Settings::m_this;

std::string Settings::getSetting(std::ifstream* input)
{
	std::string in, word; 

	std::getline(*input, in);
	std::istringstream line(in);

	std::getline(line, word, '\t');
	std::getline(line, word, '\t');

	return word;
}

int Settings::getSsaoSetting()
{
	if (Graphics::getInstance()->getSSAOquality() == L"OFF")
		return 1;
	else if (Graphics::getInstance()->getSSAOquality() == L"LOW")
		return 2;
	else if (Graphics::getInstance()->getSSAOquality() == L"HIGH")
		return 3;
	return 0;
}

void Settings::getControlSetting(std::ifstream* input, Controls::ControlFunction function)
{
	std::string in, word;

	std::getline(*input, in);
	std::istringstream line(in);

	std::getline(line, word, '\t');
	std::getline(line, word, '\t');
	Controls::reMapControl(function, DirectX::Keyboard::Keys(std::stoi(word)));
	std::getline(line, word, '\t');
	Controls::reMapControl(function, IO::MouseButton(std::stoi(word)));
	std::getline(line, word, '\t');
	Controls::reMapControl(function, GamePadButton(std::stoi(word)));
}

Settings::Settings()
{
}

Settings* Settings::getInstance()
{
	return &m_this;
}

void Settings::loadAllSettings()
{
	std::ifstream file;

	file.open(m_this.m_filePath);

	if (file.is_open())
	{
		std::string name = getSetting(&file);

		//Hardcoded exception to avoid issues with old playerSettings file
		if (name.substr(0, 5) == "name=")
		{
			file.close();
			return;
		}

		Client::getInstance()->m_name = name;
		AudioController::getInstance()->setMasterVolume(std::stof(getSetting(&file)));
		AudioController::getInstance()->setMusicVolume(std::stof(getSetting(&file)));
		AudioController::getInstance()->setEffectsVolume(std::stof(getSetting(&file)));

		IO::get()->setMouseSensitivity(std::stof(getSetting(&file)));
		GP::getInstance()->setControllerSensitivity(std::stof(getSetting(&file)));
		GP::getInstance()->setVibrationIntensity(std::stof(getSetting(&file)));

		Graphics::getInstance()->setFov(std::stof(getSetting(&file)));
		Graphics::getInstance()->setFxaaEnabled(std::stoi(getSetting(&file)));
		Graphics::getInstance()->setVsyncEnabled(std::stoi(getSetting(&file)));
		Graphics::getInstance()->setBloomEnabled(std::stoi(getSetting(&file)));

		int ssao = std::stoi(getSetting(&file));
		switch (ssao)
		{
		case 1:
			Graphics::getInstance()->setSSAOquality(L"OFF");
			break;
		case 2:
			Graphics::getInstance()->setSSAOquality(L"LOW");
			break;
		case 3:
			Graphics::getInstance()->setSSAOquality(L"HIGH");
			break;
		default:
			break;
		}

		int screenMode = std::stoi(getSetting(&file));
		int x = std::stoi(getSetting(&file));
		int y = std::stoi(getSetting(&file));

		RECT desktop;
		HWND hDesktop;
		if (ScreenMode(screenMode) == ScreenMode::Screen_Windowed)
		{
			/*WinResizeEvent resizeEvent;
			resizeEvent.width = x;
			resizeEvent.height = y;
			resizeEvent.dispatch();*/

			WinModeEvent event;
			event.width = x;
			event.height = y;
			event.mode = WinModeEvent::Mode_Windowed;
			event.dispatch();
		}
		else if (ScreenMode(screenMode) == ScreenMode::Screen_Fullscreen)
		{
			//WinResizeEvent resizeEvent;
			//resizeEvent.width = x;
			//resizeEvent.height = y;
			//resizeEvent.dispatch();

			hDesktop = GetDesktopWindow();
			GetWindowRect(hDesktop, &desktop);

			WinModeEvent event;
			event.width = desktop.right;
			event.height = desktop.bottom;
			event.mode = WinModeEvent::Mode_Fullscreen;
			event.dispatch();
		}
		else if (ScreenMode(screenMode) == ScreenMode::Screen_Borderless)
		{
			hDesktop = GetDesktopWindow();
			GetWindowRect(hDesktop, &desktop);

			WinModeEvent event;
			event.width = desktop.right;
			event.height = desktop.bottom;
			event.mode = WinModeEvent::Mode_Borderless;
			event.dispatch();
		}

		Client::getInstance()->m_serverName = SimpleFilesystem::str2wstr(getSetting(&file));

		//Load control scheme
		std::string in;
		std::getline(file, in);
		if (in == "Controls:")
		{
			getControlSetting(&file, Controls::JUMP);
			getControlSetting(&file, Controls::GRAPPLE);
			getControlSetting(&file, Controls::THROW);
			getControlSetting(&file, Controls::DIG);
			getControlSetting(&file, Controls::SCAN);
			getControlSetting(&file, Controls::INTERACT);
			getControlSetting(&file, Controls::SCOREBOARD);
		}

		in = getSetting(&file);
		if (in != "")
			Graphics::getInstance()->setVolymetricLight(std::stoi(in));
	}

	file.close();
}

void Settings::saveAllSettings()
{
	std::ofstream file;
	file.open(m_this.m_filePath);

	if (file.is_open())
	{
		file << "Name\t" << Client::getInstance()->m_name << "\n";
		file << "MasterVolume\t" << AudioController::getInstance()->getMasterVolume() << "\n";
		file << "MusicVolume\t" << AudioController::getInstance()->getMusicVolume() << "\n";
		file << "EffectsVolume\t" << AudioController::getInstance()->getEffectsVolume() << "\n";
		file << "MouseSensitivity\t" << IO::get()->getMouseSensitivity() << "\n";
		file << "ControllerSensitivity\t" << GP::getInstance()->getControllerSensitivity() << "\n";
		file << "VibrationIntensity\t" << GP::getInstance()->getVibrationIntensity() << "\n";
		file << "FOV\t" << Graphics::getInstance()->getActiveCamera().projectionProperties().m_fieldOfView * 180.0f / 3.14159f << "\n";
		file << "FXAA\t" << Graphics::getInstance()->getFxaaEnabled() << "\n";
		file << "Vsync\t" << Graphics::getInstance()->getVsyncEnabled() << "\n";
		file << "Bloom\t" << Graphics::getInstance()->getBloomEnabled() << "\n";
		file << "SSAO\t" << getSsaoSetting() << "\n";
		file << "ScreenMode\t" << (int)Graphics::getInstance()->getScreenMode() << "\n";
		file << "ResolutionX\t" << Graphics::getInstance()->getScreenSize().x << "\n";
		file << "ResolutionY\t" << Graphics::getInstance()->getScreenSize().y << "\n";

		using convert_typeX = std::codecvt_utf8<wchar_t>;
		std::wstring_convert<convert_typeX, wchar_t> converterX;
		file << "Server\t" << converterX.to_bytes(Client::getInstance()->m_serverName);

		file << "\nControls:\n";
		file << "Jump\t" << (int)Controls::getKeyboardBinding(Controls::JUMP) << "\t" << Controls::getMouseBinding(Controls::JUMP) << "\t" << Controls::getGamePadBinding(Controls::JUMP) << "\n";
		file << "Grapple\t" << (int)Controls::getKeyboardBinding(Controls::GRAPPLE) << "\t" << Controls::getMouseBinding(Controls::GRAPPLE) << "\t" << Controls::getGamePadBinding(Controls::GRAPPLE) << "\n";
		file << "Throw\t" << (int)Controls::getKeyboardBinding(Controls::THROW) << "\t" << Controls::getMouseBinding(Controls::THROW) << "\t" << Controls::getGamePadBinding(Controls::THROW) << "\n";
		file << "Dig\t" << (int)Controls::getKeyboardBinding(Controls::DIG) << "\t" << Controls::getMouseBinding(Controls::DIG) << "\t" << Controls::getGamePadBinding(Controls::DIG) << "\n";
		file << "Scan\t" << (int)Controls::getKeyboardBinding(Controls::SCAN) << "\t" << Controls::getMouseBinding(Controls::SCAN) << "\t" << Controls::getGamePadBinding(Controls::SCAN) << "\n";
		file << "Interact\t" << (int)Controls::getKeyboardBinding(Controls::INTERACT) << "\t" << Controls::getMouseBinding(Controls::INTERACT) << "\t" << Controls::getGamePadBinding(Controls::INTERACT) << "\n";
		file << "Scoreboard\t" << (int)Controls::getKeyboardBinding(Controls::SCOREBOARD) << "\t" << Controls::getMouseBinding(Controls::SCOREBOARD) << "\t" << Controls::getGamePadBinding(Controls::SCOREBOARD) << "\n";

		file << "VolumetricLights\t" << Graphics::getInstance()->getVolymetricLight() << "\n";
	}

	file.close();
}
