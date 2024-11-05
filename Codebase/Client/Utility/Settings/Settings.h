#pragma once
#include "Controls.h"

class Settings
{
private:
	static Settings m_this;

	std::string m_filePath_old = "playerSettings.txt";
	std::string m_filePathJson = "playerSettings.json";

	static std::string getSetting(std::ifstream* input);
	static int getSsaoSetting();
	static void getControlSetting(std::ifstream* input, Controls::ControlFunction function);
	Settings();
public:
	static Settings* getInstance();

	static void loadAllSettings_old(); 
	static void loadAllSettingsJson();

	static void saveAllSettings_old();
	static void saveAllSettingsJson();
};