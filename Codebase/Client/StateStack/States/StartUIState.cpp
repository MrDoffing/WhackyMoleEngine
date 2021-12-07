#include "pch.h"
#include "StartUIState.h"
#include "IOHandler.h"
#include "States.h"
#include "Client.h"
#include "Settings.h"

#define NOMINMAX
#include <windows.h>
#pragma comment(lib, "Shell32.lib")
#include <ShellAPI.h>

void StartUIState::updateTitleAnimation(double dt)
{
	// Set position of all the objects
	float2 clientSize = float2((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	float2 titleCenter = float2(clientSize.x * 0.5f - 15.0f, clientSize.y * 0.5f - 250.0f);
	float2 FusePosition = titleCenter + float2(325, -120);
	float2 SparkleBombPosition = titleCenter + float2(225, -90);
	float2 SparkleEPosition = titleCenter + float2(105, 140);
	float2 SparkleMPosition = titleCenter + float2(-350, -120);

	// Update animation of the objects
	m_titleAnimationTimer += (float)dt;
	float animationLoop = 0.5f;
	float animation = Map(fmod(m_titleAnimationTimer, animationLoop), 0, animationLoop, 0, 1);

	// Set title animation
	float pickSpeed = 1.0f;
	float pickAnim = animation * DirectX::XM_PI * 1.f * pickSpeed;
	float pickRot = -(1 - (float)pow(1 - abs(cos(pickAnim)), 6)) * 30 - 30;
	m_mineralMadness->setAbsolutePosition(titleCenter.x, titleCenter.y);
	m_mineralMadness->setRotation(pickRot);

	// Set fuse animation
	m_fuse->setAbsolutePosition(FusePosition.x, FusePosition.y);

	// Set sparkle animations
	m_sparkleBomb->setAbsolutePosition(SparkleBombPosition.x, SparkleBombPosition.y);
	m_sparkleM->setAbsolutePosition(SparkleEPosition.x, SparkleEPosition.y);
	m_sparkleE->setAbsolutePosition(SparkleMPosition.x, SparkleMPosition.y);


	////float2 FusePosition = titleCenter + float2(-35, 0);
	//float2 mineralPosition = titleCenter + float2(30, -45);

	//float pickSpeed = 1.f;
	//float pickAnim = animation * DirectX::XM_PI * 1.f * pickSpeed;

	//m_fuse->setAbsolutePosition(FusePosition.x, FusePosition.y);

	//m_fuse->setTranslation(D2D1::Matrix3x2F::Translation(FusePosition.x - 0, FusePosition.y - 80));
	//float pickRot = -(1 - (float)pow(1 - abs(cos(pickAnim)), 6)) * 30 - 30;
	//m_fuse->setRotation(pickRot);

	//float mineralAnim = animation;
	//mineralAnim = Map(mineralAnim, 0.5f, 0.7f, 0, 1);
	//mineralAnim = Clamp<float>(mineralAnim, 0, 1);

	//m_sparkleM->setAbsolutePosition(mineralPosition.x, mineralPosition.y);
	//m_sparkleM->setTranslation(D2D1::Matrix3x2F::Translation(mineralPosition.x - 40, mineralPosition.y - 40));
	//float mineralRot = sin(mineralAnim * DirectX::XM_PI * 2 * 1) * 10;
	//m_sparkleM->setRotation(mineralRot);
	//float mineralScale = Map(-sin(mineralAnim * DirectX::XM_PI * 4), -1, 1, 0.9f, 1.1f);
	//m_sparkleM->setScale(mineralScale);
}

StartUIState::StartUIState() : StateItem("StartUIState")
{
	m_serverList.push_back(ServerItem(L"Albin", "79.138.39.73"));
	m_serverList.push_back(ServerItem(L"Filip", "188.148.27.120"));
	m_serverList.push_back(ServerItem(L"Simon", "85.24.169.68"));
	m_serverList.push_back(ServerItem(L"Linus", "188.148.17.228"));
	m_serverList.push_back(ServerItem(L"Elin", "158.174.92.229"));
#if DEV_MODE
	m_serverList.push_back(ServerItem(L"Nath [Local]", "192.168.1.171"));
	m_serverList.push_back(ServerItem(L"Localhost", "127.0.0.1"));
#endif
	m_serverList.push_back(ServerItem(L"Custom", "0.0.0.0"));

	// Create the most common formats we will use
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Luckiest Guy", 120.0f);

	m_mineralMadness = std::make_unique<SVGLoader>(GridPosition(GRID_X::X10, GRID_Y::YMIN, 836.0f, 300.0f, GRID_POSITION_TYPE::CENTER), L"MineralMadness.svg");
	m_fuse = std::make_unique<SVGLoader>(GridPosition(GRID_X::X10, GRID_Y::YMIN, 66.0f, 66.0f, GRID_POSITION_TYPE::CENTER), L"Fuse.svg");
	m_sparkleBomb = std::make_unique<SVGLoader>(GridPosition(GRID_X::X20, GRID_Y::Y13, 51.0f, 51.0f, GRID_POSITION_TYPE::CENTER), L"Sparkle.svg");
	m_sparkleM = std::make_unique<SVGLoader>(GridPosition(GRID_X::X1, GRID_Y::Y13, 51.0f, 51.0f, GRID_POSITION_TYPE::CENTER), L"Sparkle.svg");
	m_sparkleE = std::make_unique<SVGLoader>(GridPosition(GRID_X::X15, GRID_Y::Y3, 51.0f, 51.0f, GRID_POSITION_TYPE::CENTER), L"Sparkle.svg");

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
	{
		m_serverListDropDown->addDropDownOption(m_serverList.at(i).m_name, dropDownBodyFormat);

		if (m_serverList.at(i).m_name == Client::getInstance()->m_serverName)
		{
			m_serverListDropDown->setSelectedOption(m_serverList.at(i).m_name);
			Client::getInstance()->setServerIP(m_serverList.at(i).m_ip);
		}
	}
	m_ipInput = std::make_unique<Input>(GridPosition(GRID_X::X12, GRID_Y::Y1, 250.0f, 50.0f, GRID_POSITION_TYPE::TOP_RIGHT), L"Input IP");
	m_ipInput->setInputLimit(14);

	disconnectedPopup = std::make_shared<Tutorial>(GridPosition(GRID_X::XMIN, GRID_Y::YMIN, 200.0f, 100.0f, GRID_POSITION_TYPE::TOP_LEFT), L"Error", L"Connection to server was lost.", 0.0f);
}

StartUIState::~StartUIState()
{
	
}

void StartUIState::init()
{
}

void StartUIState::update(double dt)
{
	float x = (float)Graphics::getInstance()->getClientSize().x;
	float y = (float)Graphics::getInstance()->getClientSize().y;
	if (x * 9.0f / 16.0f > y)
		y = x * 9.0f / 16.0f;
	else
		x = y * 16.0f / 9.0f;
	m_background->setAbsolutePosition(0.0f, x, 0.0f, y);

	if (m_playButton->checkMouseClick())
	{
		// For lobby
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
	}

	if (m_settingsButton->checkMouseClick())
	{
		push<SettingsUIState>();
	}

	if (m_controlsButton->checkMouseClick())
	{
		push<ControlsUIState>();
	}

	disconnectedPopup->updateTimeVisiable((float)dt);
	if (Client::getInstance()->m_gameState == ClientGameState::disconnected)
	{
		Client::getInstance()->m_gameState = ClientGameState::offline;
		disconnectedPopup->setTimeVisiable(3.0f);
	}

	if (m_feedbackButton->checkMouseClick())
	{
		ShellExecute(NULL, TEXT("open"), TEXT("https://forms.gle/1uMeBqQqf6uZNJTM7"), NULL, NULL, 0);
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
		if (m_serverListDropDown->getSelectedTextOption() == L"Custom")
		{
			m_drawIpInput = true;
		}
		else
		{
			m_drawIpInput = false;

			for (int i = 0; i < m_serverList.size(); i++)
			{
				if (m_serverListDropDown->getSelectedTextOption() == m_serverList.at(i).m_name)
				{
					Client::getInstance()->setServerIP(m_serverList.at(i).m_ip);
					Client::getInstance()->m_serverName = m_serverList.at(i).m_name;
					Settings::saveAllSettings();
				}
			}
		}
	}

	// Input widget
	if (m_drawIpInput && m_ipInput->checkInput(float(dt)))
	{
		using convert_type = std::codecvt_utf8<wchar_t>;
		std::wstring_convert<convert_type, wchar_t> converter;
		Client::getInstance()->setServerIP(converter.to_bytes(m_ipInput->getInput()));
		Client::getInstance()->m_serverName = L"Custom";
	}

	// Title animation
	updateTitleAnimation(dt);
}

void StartUIState::draw()
{

}

void StartUIState::drawUI()
{
	Graphics2D::BeginDraw();

	m_background->render();

	m_mineralMadness->render();
	m_fuse->render();
	m_sparkleBomb->render();
	m_sparkleM->render();
	m_sparkleE->render();

	m_playButton->render();
	m_sandboxButton->render();
	m_settingsButton->render();
	m_controlsButton->render();
	m_feedbackButton->render();
#if DEV_MODE
	m_testingStateButton->render();
#endif
	m_exitButton->render();

	if (m_drawIpInput)
	{
		m_ipInput->render();
	}
	m_serverListDropDown->render();

	disconnectedPopup->render();

	if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
	{
		m_mouse.render();
	}

	Graphics2D::EndDraw();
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
