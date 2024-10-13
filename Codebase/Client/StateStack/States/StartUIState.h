#pragma once
#include "StateItem.h"
#include "_UIWidgets.h"
#include "CommonMenuFoundation.h"
#include "IpAddress.h"

// UI examples to showcase how they work
class StartUIState : public StateItem, public CommonMenuFoundation
{
private:
	struct ServerItem
	{
		std::wstring m_name;
		IpAddress m_ip;

		ServerItem(std::wstring name, IpAddress ip)
		{
			m_name = name;
			m_ip = ip;
		}
	};
	std::shared_ptr<SVGLoader> m_mineralMadness;
	std::shared_ptr<SVGLoader> m_fuse;
	std::shared_ptr<SVGLoader> m_sparkleBomb;
	std::shared_ptr<SVGLoader> m_sparkleM;
	std::shared_ptr<SVGLoader> m_sparkleE;
	float m_titleAnimationTimer = 0;

	std::unique_ptr<Button> m_playButton;
	std::unique_ptr<Button> m_sandboxButton;
	std::unique_ptr<Button> m_settingsButton;
	std::unique_ptr<Button> m_controlsButton;
	std::unique_ptr<Button> m_testingStateButton;
	std::unique_ptr<Button> m_editorStateButton;
	std::unique_ptr<Button> m_exitButton;
	//std::unique_ptr<Button> m_feedbackButton;

	std::unique_ptr<Input> m_ipInput;

	bool m_loadSandbox = false;
	bool m_drawIpInput = false;

	std::unique_ptr<DropDownSelection> m_serverListDropDown;
	std::vector<ServerItem> m_serverList;

	std::shared_ptr<Tutorial> disconnectedPopup;
	int m_selectedButton = -1;

	void updateHover();
	void updateTitleAnimation(double dt);
public:
	StartUIState();
	~StartUIState();

	void init() override;
	void update(double dt) override;
	void draw() override;
	void drawUI() override;
	void play() override;
	void pause() override;
	void restart() override;
};