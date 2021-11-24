#include "pch.h"
#include "StartUIState.h"
#include "IOHandler.h"
#include "States.h"
#include "Client.h"

#define NOMINMAX
#include <windows.h>
#pragma comment(lib, "Shell32.lib")
#include <ShellAPI.h>

StartUIState::StartUIState() : StateItem("StartUIState")
{
	m_serverList.push_back(ServerItem(L"Albin", "79.138.39.73"));
	m_serverList.push_back(ServerItem(L"Filip", "188.148.27.120"));
	m_serverList.push_back(ServerItem(L"Simon", "85.24.169.68"));
	m_serverList.push_back(ServerItem(L"Linus", "188.148.17.228"));
	m_serverList.push_back(ServerItem(L"Elin", "158.174.92.229"));
	m_serverList.push_back(ServerItem(L"Nath [Local]", "192.168.1.171"));

	// Create the most common formats we will use
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 120.0f);

	m_title = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y1, 1000.0f, 150.0f, GRID_POSITION_TYPE::CENTER), titleTextFormat, L"Mineral Madness");

	// Create buttons
	m_playButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y10, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"PLAY", 10.0f);
	m_sandboxButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y12, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"SANDBOX", 10.0f);
	m_settingsButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y14, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"SETTINGS", 10.0f);
	m_controlsButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y16, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"HOW TO PLAY", 10.0f);
	m_exitButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y20, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"EXIT", 10.0f);
	m_feedbackButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y18, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"FEEDBACK", 10.0f);
#if DEV_MODE
	m_testingStateButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y1, 300.0f, 45.0f, GRID_POSITION_TYPE::BOTTOM), buttonTextFormat, L"TESTING STATE", 10.0f);
#endif

	std::shared_ptr<TextFormat> dropDownTitleFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 24.0f);
	dropDownTitleFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
	std::shared_ptr<TextFormat> dropDownBodyFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 18.0f);
	dropDownBodyFormat->setTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);

	m_serverListDropDown = std::make_unique<DropDownSelection>(GridPosition(GRID_X::X1, GRID_Y::Y1, 150.0f, 30.0f, GRID_POSITION_TYPE::TOP_RIGHT), dropDownTitleFormat, dropDownBodyFormat, L"Server:", m_serverList.at(0).m_name, 150.0f);
	for (int i = 1; i < m_serverList.size(); i++)
		m_serverListDropDown->addDropDownOption(m_serverList.at(i).m_name, dropDownBodyFormat);

	m_loadingText = std::make_unique<Text>(GridPosition(GRID_X::X10, GRID_Y::Y13, 300.0f, 50.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"Loading ...");
	m_loadingImage = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"Loading.png");




	//Input testing
	m_inputTest = std::make_unique<Input>(GridPosition(GRID_X::X10, GRID_Y::Y10, 300.0f, 45.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), L"INPUT");
	m_inputButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y18, 300.0f, 45.0f, GRID_POSITION_TYPE::BOTTOM_LEFT), buttonTextFormat, L"INPUT", 10.0f);
}

void StartUIState::init()
{
}

void StartUIState::update(double dt)
{
	m_background->setAbsolutePosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y);

	if (m_playButton->checkMouseClick())
	{
		// For lobby
		Client::getInstance()->m_connectingTo = Client::ConnectTo::Server;
		push<ConnectingUIState>();
	}

	if (m_loadSandbox)
	{
		// For single player
		m_loadSandbox = false;
		StartGameEvent event;
		event.dispatch();
	}

	if (m_sandboxButton->checkMouseClick())
	{
		m_loadSandbox = true;
		m_loadingImage->setAbsolutePosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y);
	}

	if (m_settingsButton->checkMouseClick())
	{
		push<SettingsUIState>();
	}

	if (m_controlsButton->checkMouseClick())
	{
		push<ControlsUIState>();
	}

	if (m_feedbackButton->checkMouseClick())
	{
		ShellExecute(NULL, TEXT("open"), TEXT("https://forms.gle/qKCYdunsbsLkrkrp9"), NULL, NULL, 0);
	}

#if DEV_MODE
	if (m_testingStateButton->checkMouseClick())
	{
		push<TestingState>();
	}
#endif

	if (m_exitButton->checkMouseClick())
	{
		pop_one(false);
	}
	
	if (m_serverListDropDown->checkMouseClick())
	{
		for (int i = 0; i < m_serverList.size(); i++)
		{
			if (m_serverListDropDown->getSelectedTextOption() == m_serverList.at(i).m_name)
				Client::getInstance()->setServerIP(m_serverList.at(i).m_ip);
		}
	}


	
	//Input testing
	if (m_inputing)
	{
		int in = IO::get()->checkKeyPress();

		if (in >= 48 && in <= 90)
			m_inputString.append(1, char(in));
		else if (in >= 187 && in <= 190)
			m_inputString.append(1, char(in - 144));
		else if (in == 32)
			m_inputString.append(" ");
		else if (IO::get()->keyPressed(DirectX::Keyboard::Back))
			m_inputString.erase(m_inputString.size() - 1);

		m_inputButton->setText(SimpleFilesystem::str2wstr(m_inputString));
	}

	if (m_inputButton->checkMouseClick() || (IO::get()->keyPressed(DirectX::Keyboard::Enter) && m_inputing))
	{
		m_inputing = !m_inputing;
		m_inputString = "";

		if (m_inputing)
			m_inputButton->setButtonColor(Color(0xffff00, 1.0f), Color(0x999900, 1.0f), Color(0x444400, 1.0f));
		else
			m_inputButton->setButtonColor(Color(0x6b3e75, 0.0f), Color(0x6b3e75, 1.0f), Color(0x45293f, 1.0f));
	}

	m_inputTest->checkInput((float)dt);
}

void StartUIState::draw()
{

}

void StartUIState::drawUI()
{
	Graphics::getInstance()->get2DdeviceContext()->BeginDraw();
	m_background->render();

	m_title->render();
	m_playButton->render();
	m_sandboxButton->render();
	m_settingsButton->render();
	m_controlsButton->render();
	m_feedbackButton->render();
#if DEV_MODE
	m_testingStateButton->render();
#endif
	m_exitButton->render();
	m_serverListDropDown->render();
	
	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
	{
		m_mouse.render();
	}

	if (m_loadSandbox)
	{
		IO::get()->setMouseModeRelative();
		//m_loadingImage->render();
		//m_loadingText->render();
	}




	//Input testing
	m_inputButton->render();
	m_inputTest->render();

	Graphics::getInstance()->get2DdeviceContext()->EndDraw();
}

void StartUIState::play()
{
	m_background = std::make_unique<Image>(GridPosition(0.0f, (float)Graphics::getInstance()->getScreenSize().x, 0.0f, (float)Graphics::getInstance()->getScreenSize().y), L"mine.png");
	Client::getInstance()->m_networkActive = false;
}

void StartUIState::pause()
{
	m_background.reset();
}

void StartUIState::restart()
{
}
