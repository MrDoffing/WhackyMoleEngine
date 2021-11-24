#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"

// UI examples to showcase how they work
class StartUIState : public StateItem
{
private:
	struct ServerItem
	{
		std::wstring m_name;
		std::string m_ip;

		ServerItem(std::wstring name, std::string ip)
		{
			m_name = name;
			m_ip = ip;
		}
	};
	std::unique_ptr<Text> m_title;

	std::unique_ptr<Button> m_playButton;
	std::unique_ptr<Button> m_sandboxButton;
	std::unique_ptr<Button> m_settingsButton;
	std::unique_ptr<Button> m_controlsButton;
	std::unique_ptr<Button> m_testingStateButton;
	std::unique_ptr<Button> m_exitButton;
	std::unique_ptr<Button> m_feedbackButton;

	MouseIcon m_mouse;

	std::unique_ptr<Image> m_background;

	bool m_loadSandbox = false;
	std::unique_ptr<Image> m_loadingImage;
	std::unique_ptr<Text> m_loadingText;
	
	std::unique_ptr<DropDownSelection> m_serverListDropDown;
	std::vector<ServerItem> m_serverList;


	//Input testing
	std::unique_ptr<Button> m_inputButton;
	bool m_inputing = false;
	std::string m_inputString = "";

	std::unique_ptr<Input> m_inputTest;

public:
	StartUIState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};