#pragma once
#include "Controls.h"

class Settings
{
private:
	static Settings m_this;

	std::string m_filePath = "playerSettings.txt";

	static std::string getSetting(std::ifstream* input);
	static int getSsaoSetting();
	static void getControlSetting(std::ifstream* input, Controls::ControlFunction function);

	Settings();
public:
	static Settings* getInstance();

	static void loadAllSettings();
	static void saveAllSettings();
};