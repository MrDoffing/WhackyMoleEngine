#include "pch.h"
#include "Settings.h"
#include "Graphics.h"
#include "AudioController.h"
#include "GamePadHandler.h"
#include "IOHandler.h"
#include "Controls.h"
#include "JsonCpp/include/json/json.h"

static const std::string c_filePathJson = "playerSettings.json";

Settings Settings::m_this;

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

Settings::Settings()
{
}

Settings* Settings::getInstance()
{
	return &m_this;
}

void Settings::loadAllSettingsJson()
{
	std::ifstream file(c_filePathJson);
	if (!file.is_open())
	{
		ErrorLogger::logError("Failed to open settings.");
		RECT desktop;
		HWND hDesktop = GetDesktopWindow();
		GetWindowRect(hDesktop, &desktop);

		WinModeEvent event;
		event.width = desktop.right;
		event.height = desktop.bottom;
		event.mode = ScreenMode::Screen_Borderless;
		event.dispatch();
		return;
	}
	// Set locale to C to ensure locale-independent number parsing (avoids comma decimal separator issues)
	std::locale oldLocale = std::locale::global(std::locale("C"));
	Json::Value node_root;
	file >> node_root;
	std::locale::global(oldLocale); // Restore previous locale

	const Json::Value& node_sound = node_root["sound"];
	if (node_sound)
	{
		AudioController::getInstance()->setMasterVolume(node_sound.get("masterVolume", 0.5f).asFloat());
		AudioController::getInstance()->setMusicVolume(node_sound.get("musicVolume", 0.2f).asFloat());
		AudioController::getInstance()->setEffectsVolume(node_sound.get("effectsVolume", 0.5f).asFloat());
	}

	const Json::Value& node_controlls = node_root["controlls"];
	if (node_controlls)
	{
		IO::get()->setMouseSensitivity(node_controlls.get("mouseSensitivity", 1.f).asFloat());
		GP::getInstance()->setControllerSensitivity(node_controlls.get("controllerSensitivity", 1.f).asFloat());
		GP::getInstance()->setVibrationIntensity(node_controlls.get("vibrationIntensity", 0.8f).asFloat());
	}

	const Json::Value& node_graphics = node_root["graphics"];
	if (node_graphics)
	{
		auto graphics = Graphics::getInstance();
		graphics->setFov(node_graphics.get("fov", 72.f).asFloat(), 2);
		graphics->setFxaaEnabled(node_graphics.get("fxaa", true).asBool());
		graphics->setVsyncEnabled(node_graphics.get("vsync", true).asBool());
		graphics->setBloomEnabled(node_graphics.get("bloom", true).asBool());
		graphics->setVolymetricLight(node_graphics.get("volumetricLights", true).asBool());
		graphics->setMossQuality(static_cast<MossQualityChangedEvent::MossQualitySetting>(
			node_graphics.get("mossQuality", 0).asInt()));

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

		ScreenMode screenMode = static_cast<ScreenMode>(node_graphics.get("screenMode", 2).asInt());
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
		getControlSettingJson(node_keyBinds["grapple"], Controls::MOVEMENT);
		getControlSettingJson(node_keyBinds["secondary"], Controls::PRIMARY_SPECIAL);
		getControlSettingJson(node_keyBinds["primary"], Controls::PRIMARY);
		getControlSettingJson(node_keyBinds["scan"], Controls::SCANNER);
		getControlSettingJson(node_keyBinds["interact"], Controls::INTERACT);
		getControlSettingJson(node_keyBinds["scoreboard"], Controls::SCOREBOARD);
		getControlSettingJson(node_keyBinds["activatePowerup"], Controls::ACTIVATE_POWER_UP);
	}

	const Json::Value& node_misc = node_root["misc"];
	if (node_misc)
	{
		m_this.m_showTutorialPrompt = node_misc.get("showTutorialPrompt", true).asBool();
		m_this.m_showFeedbackPrompt = node_misc.get("showFeedbackPrompt", false).asBool();
		m_this.m_showFpsText = node_misc.get("showFpsText", false).asBool();
	}

	const Json::Value& node_language = node_root["language"];
	std::string preferredLanguage = "STEAM";
	if (node_language.isString())
	{
		preferredLanguage = node_language.asString();
	}
	else if (node_language.isObject())
	{
		preferredLanguage = node_language.get("preferred", "STEAM").asString();
	}

	setPreferredLanguageCode(preferredLanguage);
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

	Json::Value node_root;

	Json::Value& node_sound = node_root["sound"];
	node_sound["masterVolume"] = AudioController::getInstance()->getMasterVolume();
	node_sound["musicVolume"] = AudioController::getInstance()->getMusicVolume();
	node_sound["effectsVolume"] = AudioController::getInstance()->getEffectsVolume();

	Json::Value& node_controlls = node_root["controlls"];
	node_controlls["mouseSensitivity"] = IO::get()->getMouseSensitivity();
	node_controlls["controllerSensitivity"] = GP::getInstance()->getControllerSensitivity();
	node_controlls["vibrationIntensity"] = GP::getInstance()->getVibrationIntensity();

	Json::Value& node_graphics = node_root["graphics"];
	node_graphics["fov"] = Graphics::getInstance()->getCamera(2).projectionProperties().m_fieldOfView * 180.0f / 3.14159f;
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
	node_keybinds["grapple"] = makeKeybind(Controls::MOVEMENT);
	node_keybinds["secondary"] = makeKeybind(Controls::PRIMARY_SPECIAL);
	node_keybinds["primary"] = makeKeybind(Controls::PRIMARY);
	node_keybinds["scan"] = makeKeybind(Controls::SCANNER);
	node_keybinds["interact"] = makeKeybind(Controls::INTERACT);
	node_keybinds["scoreboard"] = makeKeybind(Controls::SCOREBOARD);
	node_keybinds["activatePowerup"] = makeKeybind(Controls::ACTIVATE_POWER_UP);

	Json::Value& node_misc = node_root["misc"];
	node_misc["showTutorialPrompt"] = m_this.m_showTutorialPrompt;
	node_misc["showFeedbackPrompt"] = m_this.m_showFeedbackPrompt;
	node_misc["showFpsText"] = m_this.m_showFpsText;

	Json::Value& node_language = node_root["language"];
	node_language["preferred"] = m_this.m_preferredLanguageCode;

	file << node_root;
	file.close();
}

bool Settings::getShowTutorialPrompt()
{
	return m_this.m_showTutorialPrompt;
}

void Settings::setShowTutorialPrompt(bool show)
{
	m_this.m_showTutorialPrompt = show;
}

bool Settings::getShowFeedbackPrompt()
{
	return m_this.m_showFeedbackPrompt;
}

void Settings::setShowFeedbackPrompt(bool show)
{
	m_this.m_showFeedbackPrompt = show;
}

bool Settings::getShowFpsText()
{
	return m_this.m_showFpsText;
}

void Settings::setShowFpsText(bool show)
{
	m_this.m_showFpsText = show;
}

std::string Settings::getPreferredLanguageCode()
{
	return m_this.m_preferredLanguageCode;
}

void Settings::setPreferredLanguageCode(const std::string& languageCode)
{
	if (languageCode.empty())
	{
		m_this.m_preferredLanguageCode = "STEAM";
		return;
	}

	m_this.m_preferredLanguageCode = languageCode;
}
