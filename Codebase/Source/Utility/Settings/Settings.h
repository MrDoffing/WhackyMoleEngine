#pragma once

#include <string>

class Settings
{
private:
	static Settings m_this;

	bool m_showTutorialPrompt = true;
	bool m_showFeedbackPrompt = false;
	bool m_showFpsText = false;
	std::string m_preferredLanguageCode = "STEAM";

	Settings();

public:
	static Settings* getInstance();

	static void loadAllSettingsJson();
	static void saveAllSettingsJson();

	static bool getShowTutorialPrompt();
	static void setShowTutorialPrompt(bool show);
	static bool getShowFeedbackPrompt();
	static void setShowFeedbackPrompt(bool show);
	static bool getShowFpsText();
	static void setShowFpsText(bool show);

	static std::string getPreferredLanguageCode();
	static void setPreferredLanguageCode(const std::string& languageCode);
};