#include "pch.h"
#include "Settings.h"
#include "Network.h"
#include "Graphics.h"
#include "AudioController.h"
#include "GamePadHandler.h"
#include "IOHandler.h"
#include "Controls.h"
#include "JsonCpp/include/json/json.h"

static const std::string c_filePathJson = "playerSettings.json";

int getSsaoSetting()
{
	if (Graphics::getInstance()->getSSAOquality() == L"OFF")
		return 1;
	else if (Graphics::getInstance()->getSSAOquality() == L"LOW")
		return 2;
	else if (Graphics::getInstance()->getSSAOquality() == L"HIGH")
		return 3;
	return 0;
}

void getControlSettingJson(const Json::Value node, Controls::ControlFunction function)
{
	if (!node)
	{
		return;
	}
	Controls::reMapControl(function, DirectX::Keyboard::Keys(node.get("key", -1).asInt()));
	Controls::reMapControl(function, IO::MouseButton(node.get("mouse", -1).asInt()));
	Controls::reMapControl(function, GamePadButton(node.get("gamepad", -1).asInt()));
}

void Settings::loadAllSettingsJson()
{
	std::ifstream file(c_filePathJson);
	if (!file.is_open())
	{
		ErrorLogger::logError("Failed to open settings.");
		return;
	}
	Json::Value node_root;
	file >> node_root;

	Client::getInstance()->m_name = node_root.get("playerName", "player").asString();
	Client::getInstance()->m_serverName = str2wstr(node_root.get("server", "").asString());

	const Json::Value& node_sound = node_root["sound"];
	if (node_sound)
	{
		AudioController::getInstance()->setMasterVolume(node_sound.get("masterVolume", 1.f).asFloat());
		AudioController::getInstance()->setMusicVolume(node_sound.get("musicVolume", 0.5f).asFloat());
		AudioController::getInstance()->setEffectsVolume(node_sound.get("effectsVolume", 0.5f).asFloat());
	}

	const Json::Value& node_controlls = node_root["controlls"];
	if (node_controlls)
	{
		IO::get()->setMouseSensitivity(node_controlls.get("mouseSensitivity", 1.f).asFloat());
		GP::getInstance()->setControllerSensitivity(node_controlls.get("controllerSensitivity", 1.f).asFloat());
		GP::getInstance()->setVibrationIntensity(node_controlls.get("vibrationIntensity", 0.8f).asFloat());
	}

			Client::getInstance()->m_name = name;
			AudioController::getInstance()->setMasterVolume(std::stof(getSetting(&file)));
			AudioController::getInstance()->setMusicVolume(std::stof(getSetting(&file)));
			AudioController::getInstance()->setEffectsVolume(std::stof(getSetting(&file)));

		int ssao = node_graphics.get("ssao", 3).asInt();
		switch (ssao)
		{
		case 1:
			graphics->setSSAOquality(L"OFF");
			break;
		case 2:
			graphics->setSSAOquality(L"LOW");
			break;
		case 3:
			graphics->setSSAOquality(L"HIGH");
			break;
		default:
			break;
		}

		ScreenMode screenMode = static_cast<ScreenMode>(node_graphics.get("screenMode", 0).asInt());
		int x = node_graphics.get("resolutionX", 1280).asInt();
		int y = node_graphics.get("resolutionY", 720).asInt();

		switch (screenMode)
		{
		case ScreenMode::Screen_Windowed:
		case ScreenMode::Screen_Fullscreen:
		{
			WinModeEvent event;
			event.width = x;
			event.height = y;
			event.mode = screenMode;
			event.dispatch();
			break;
		}
		case ScreenMode::Screen_Borderless:
		{
			RECT desktop;
			HWND hDesktop = GetDesktopWindow();
			GetWindowRect(hDesktop, &desktop);

			WinModeEvent event;
			event.width = desktop.right;
			event.height = desktop.bottom;
			event.mode = screenMode;
			event.dispatch();
			break;
		}
		}
	}

	//Load control scheme
	const Json::Value node_keyBinds = node_root["keybinds"];
	if (node_keyBinds)
	{
		getControlSettingJson(node_keyBinds["jump"], Controls::JUMP);
		getControlSettingJson(node_keyBinds["grapple"], Controls::GRAPPLE);
		getControlSettingJson(node_keyBinds["secondary"], Controls::SECONDARY);
		getControlSettingJson(node_keyBinds["primary"], Controls::PRIMARY);
		getControlSettingJson(node_keyBinds["scan"], Controls::SCAN);
		getControlSettingJson(node_keyBinds["interact"], Controls::INTERACT);
		getControlSettingJson(node_keyBinds["scoreboard"], Controls::SCOREBOARD);
		getControlSettingJson(node_keyBinds["activatePowerup"], Controls::ACTIVATEPOWERUP);
	}
}

Json::Value makeKeybind(Controls::ControlFunction function)
{
	Json::Value node;
	node["key"] = Controls::getKeyboardBinding(function);
	node["mouse"] = Controls::getMouseBinding(function);
	node["gamepad"] = Controls::getGamePadBinding(function);
	return node;
}

void Settings::saveAllSettingsJson()
{
	std::ofstream file(c_filePathJson);
	if (!file.is_open())
	{
		ErrorLogger::logWarning("Failed to open settings.");
		printf("Failed to open settings.");
		return;
	}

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
		file << "MossQuality\t" << (int)Graphics::getInstance()->getMossQuality() << "\n";

		file << "Server\t" << wstr2str(Client::getInstance()->m_serverName);

	Json::Value& node_controlls = node_root["controlls"];
	node_controlls["mouseSensitivity"] = IO::get()->getMouseSensitivity();
	node_controlls["controllerSensitivity"] = GP::getInstance()->getControllerSensitivity();
	node_controlls["vibrationIntensity"] = GP::getInstance()->getVibrationIntensity();

	Json::Value& node_graphics = node_root["graphics"];
	node_graphics["fov"] = Graphics::getInstance()->getActiveCamera().projectionProperties().m_fieldOfView * 180.0f / 3.14159f;
	node_graphics["fxaa"] = Graphics::getInstance()->getFxaaEnabled();
	node_graphics["vsync"] = Graphics::getInstance()->getVsyncEnabled();
	node_graphics["bloom"] = Graphics::getInstance()->getBloomEnabled();
	node_graphics["ssao"] = getSsaoSetting();
	node_graphics["screenMode"] = (int)Graphics::getInstance()->getScreenMode();
	node_graphics["resolutionX"] = Graphics::getInstance()->getScreenSize().x;
	node_graphics["resolutionY"] = Graphics::getInstance()->getScreenSize().y;
	node_graphics["mossQuality"] = (int)Graphics::getInstance()->getMossQuality();
	node_graphics["volumetricLights"] = Graphics::getInstance()->getVolymetricLight();

	Json::Value& node_keybinds = node_root["keybinds"];
	node_keybinds["jump"] = makeKeybind(Controls::JUMP);
	node_keybinds["grapple"] = makeKeybind(Controls::GRAPPLE);
	node_keybinds["secondary"] = makeKeybind(Controls::SECONDARY);
	node_keybinds["primary"] = makeKeybind(Controls::PRIMARY);
	node_keybinds["scan"] = makeKeybind(Controls::SCAN);
	node_keybinds["interact"] = makeKeybind(Controls::INTERACT);
	node_keybinds["scoreboard"] = makeKeybind(Controls::SCOREBOARD);
	node_keybinds["activatePowerup"] = makeKeybind(Controls::ACTIVATEPOWERUP);
	file << node_root;
	file.close();
}
