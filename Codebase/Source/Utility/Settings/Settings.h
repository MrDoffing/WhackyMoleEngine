#pragma once

class Settings
{
private:
	static Settings m_this;

	bool m_showTutorialPrompt = true;
	bool m_showFeedbackPrompt = false;

	Settings();

public:
	static Settings* getInstance();

	static void loadAllSettingsJson();
	static void saveAllSettingsJson();

	static bool getShowTutorialPrompt();
	static void setShowTutorialPrompt(bool show);
	static bool getShowFeedbackPrompt();
	static void setShowFeedbackPrompt(bool show);
};