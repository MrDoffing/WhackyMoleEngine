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
	D2D1_POINT_2F clientSize = D2D1::Point2F((float)Graphics::getInstance()->getClientSize().x, (float)Graphics::getInstance()->getClientSize().y);
	D2D1_POINT_2F titleCenter = D2D1::Point2F(clientSize.x * 0.5f - 15.0f, clientSize.y * 0.5f - 175.0f);
	float scale = 0.8f;

	D2D1_POINT_2F FusePosition = D2D1::Point2F(titleCenter.x + (scale * 325.0f), titleCenter.y - (scale * 120.0f));
	D2D1_POINT_2F SparkleBombPosition = D2D1::Point2F(titleCenter.x + (scale * 225.0f), titleCenter.y - (scale * 90.0f));
	D2D1_POINT_2F SparkleEPosition = D2D1::Point2F(titleCenter.x + (scale * 105.0f), titleCenter.y + (scale * 140.0f));
	D2D1_POINT_2F SparkleMPosition = D2D1::Point2F(titleCenter.x - (scale * 350.0f), titleCenter.y - (scale * 120.0f));
	// Update animation of the objects
	m_titleAnimationTimer += (float)dt;
	float animationLoop = 2.f;
	float animationSpeed = 1.0f;
	float animation = Map(fmod(m_titleAnimationTimer, animationLoop), 0, animationLoop, 0, 1);

	// Set title animation
	float titleAnimation = animation * DirectX::XM_PI * 2.0f * animationSpeed;
	m_mineralMadness->setRotation(sin(titleAnimation) * 0.5f);

	// Set fuse animation
	int fuseAnimation = int(animation * 90.0f) % 360;
	m_fuse->setRotation((float)fuseAnimation);

	// Set sparkle animations
	float sparkleAnimation = animation * DirectX::XM_PI * 2.0f * animationSpeed;
	m_sparkleBomb->setRotation(-sin(sparkleAnimation) * 30.0f);
	m_sparkleM->setRotation(sin(sparkleAnimation) * 30.0f);
	m_sparkleE->setRotation(-sin(sparkleAnimation) * 30.0f);
}

StartUIState::StartUIState() : StateItem("StartUIState")
{
	m_serverList.push_back(ServerItem(L"Albin", IpAddress(79, 138, 39, 73)));
	m_serverList.push_back(ServerItem(L"Filip", IpAddress(188, 148, 29, 55)));
	m_serverList.push_back(ServerItem(L"Simon", IpAddress(158, 174, 62, 187)));
	m_serverList.push_back(ServerItem(L"Linus", IpAddress(78, 73, 12, 19)));
	m_serverList.push_back(ServerItem(L"Elin", IpAddress(158, 174, 92, 229)));
	m_serverList.push_back(ServerItem(L"Nath", IpAddress(89, 160, 68, 6)));
#if DEV_MODE
	m_serverList.push_back(ServerItem(L"Localhost", IpAddress(127, 0, 0, 1)));
#endif
	m_serverList.push_back(ServerItem(L"Custom", 0));

	// Create the most common formats we will use
	std::shared_ptr<TextFormat> buttonTextFormat = std::make_shared<TextFormat>(L"Gogono Cocoa Mochi", 30.0f);
	std::shared_ptr<TextFormat> titleTextFormat = std::make_shared<TextFormat>(L"Luckiest Guy", 120.0f);

	float2 screenSize = float2((float)Graphics::getInstance()->getScreenSize().x, (float)Graphics::getInstance()->getScreenSize().y);

	float scale = 0.8f;
	float2 logoPos(screenSize / 2 + float2(0, -screenSize.y / 4));
	float2 logoSize = float2(836.0f, 300.0f) * scale;
	m_mineralMadness = std::make_shared<SVGLoader>(GridPosition(float2(0, 0), logoSize), L"MineralMadness.svg");
	m_mineralMadness->setTranslation(logoPos);
	m_fuse = std::make_shared<SVGLoader>(GridPosition(float2(0, 0), float2(66.0f, 66.0f)), L"Fuse.svg");
	m_fuse->setTranslation(logoSize * 0.5f * float2(0.75f, -0.80f));
	m_sparkleBomb = std::make_shared<SVGLoader>(GridPosition(float2(0, 0), float2(51.0f, 51.0f) * scale * 0.5f), L"Sparkle.svg");
	m_sparkleBomb->setTranslation(logoSize * 0.5f * float2(0.50f, -0.70f));
	m_sparkleM = std::make_shared<SVGLoader>(GridPosition(float2(0, 0), float2(51.0f, 51.0f) * scale * 0.75f), L"Sparkle.svg");
	m_sparkleM->setTranslation(logoSize * 0.5f * float2(0.25f, 0.92f));
	m_sparkleE = std::make_shared<SVGLoader>(GridPosition(float2(0, 0), float2(51.0f, 51.0f) * scale * 0.65f), L"Sparkle.svg");
	m_sparkleE->setTranslation(logoSize * 0.5f * float2(-0.815f, -0.84f));

	m_mineralMadness->addChild(m_fuse);
	m_mineralMadness->addChild(m_sparkleBomb);
	m_mineralMadness->addChild(m_sparkleM);
	m_mineralMadness->addChild(m_sparkleE);

	// Create buttons
	m_playButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y10, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"[A] PLAY", 10.0f);
	m_sandboxButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y12, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"[Y] SANDBOX", 10.0f);
	m_settingsButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y14, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"SETTINGS", 10.0f);
	m_controlsButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y16, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"[X] HOW TO PLAY", 10.0f);
	m_exitButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y18, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"[B] EXIT", 10.0f);
	//m_feedbackButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y20, 300.0f, 45.0f, GRID_POSITION_TYPE::CENTER), buttonTextFormat, L"FEEDBACK", 10.0f);
#if DEV_MODE
	m_testingStateButton = std::make_unique<Button>(GridPosition(GRID_X::X10, GRID_Y::Y1, 300.0f, 45.0f, GRID_POSITION_TYPE::BOTTOM), buttonTextFormat, L"TESTING STATE", 10.0f);
	m_editorStateButton = std::make_unique<Button>(GridPosition(float2(20.f, screenSize.y - 20.f), float2(300, 45), HorAlign::Left, VerAlign::Bottom), buttonTextFormat, L"EDITOR STATE", 10.0f);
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
			Client::getInstance()->m_serverIp = m_serverList.at(i).m_ip;
			Client::getInstance()->m_serverName = m_serverList.at(i).m_name;
		}
	}
	m_ipInput = std::make_unique<Input>(GridPosition(GRID_X::X12, GRID_Y::Y1, 250.0f, 50.0f, GRID_POSITION_TYPE::TOP_RIGHT), L"Input IP");
	m_ipInput->setInputLimit(14);

	disconnectedPopup = std::make_shared<Tutorial>(GridPosition(GRID_X::X1, GRID_Y::Y1, 200.0f, 100.0f, GRID_POSITION_TYPE::TOP_LEFT), L"Error", L"Connection to server was lost.", 0.0f);
}

StartUIState::~StartUIState()
{

}

void StartUIState::init()
{
}

void StartUIState::update(double dt)
{
	CommonMenuFoundation::update(dt);

	if (GP::getInstance()->gamePadPressed(GamePadButton::A))
		m_playButton->setGamepadDown(true);
	if (m_playButton->checkMouseClick() || GP::getInstance()->gamePadReleased(GamePadButton::A))
	{
		m_playButton->setGamepadDown(false);
		if (Client::getInstance()->m_steamConnected)
		{
			// For lobby
			push<ConnectingUIState>();
		}
		else
		{
			disconnectedPopup->setText(L"Steam not connected.");
			disconnectedPopup->setTimeVisiable(3.0f);
		}
	}
	
	if (m_loadSandbox)
	{
		// For single player
		m_loadSandbox = false;
		StartGameEvent event;
		event.dispatch();
	}

	if (GP::getInstance()->gamePadPressed(GamePadButton::Y))
		m_sandboxButton->setGamepadDown(true);
	if (m_sandboxButton->checkMouseClick() || GP::getInstance()->gamePadReleased(GamePadButton::Y))
	{
		m_sandboxButton->setGamepadDown(false);
		m_loadSandbox = true;
	}

	if (m_settingsButton->checkMouseClick())
	{
		push<SettingsUIState>();
	}

	if (GP::getInstance()->gamePadPressed(GamePadButton::X))
		m_controlsButton->setGamepadDown(true);
	if (m_controlsButton->checkMouseClick() || GP::getInstance()->gamePadReleased(GamePadButton::X))
	{
		m_controlsButton->setGamepadDown(false);
		push<ControlsUIState>();
	}

	disconnectedPopup->updateTimeVisiable((float)dt);
	if (Client::getInstance()->m_gameState == ClientGameState::disconnected)
	{
		Client::getInstance()->m_gameState = ClientGameState::offline;
		disconnectedPopup->setText(L"Connection to server was lost.");
		disconnectedPopup->setTimeVisiable(3.0f);
	}

	/*if (m_feedbackButton->checkMouseClick())
	{
		ShellExecute(NULL, TEXT("open"), TEXT("https://forms.gle/1uMeBqQqf6uZNJTM7"), NULL, NULL, 0);
	}*/

#if DEV_MODE
	if (m_testingStateButton->checkMouseClick())
	{
		push<TestingState>();
	}
	if (m_editorStateButton->checkMouseClick())
	{
		StartEditorEvent event;
		event.dispatch();
	}
#endif

	if (GP::getInstance()->gamePadPressed(GamePadButton::B))
		m_exitButton->setGamepadDown(true);
	if (m_exitButton->checkMouseClick() || GP::getInstance()->gamePadReleased(GamePadButton::B))
	{
		m_exitButton->setGamepadDown(true);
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
					Client::getInstance()->m_serverIp = m_serverList.at(i).m_ip;
					Client::getInstance()->m_serverName = m_serverList.at(i).m_name;
					Settings::saveAllSettings();
				}
			}
		}
	}

	// Input widget
	if (m_drawIpInput && m_ipInput->checkInput(float(dt)))
	{
		std::wstring wStrIpAddress = m_ipInput->getInput();
		std::string strIpAddress = wstr2str(wStrIpAddress);
		Client::getInstance()->m_serverIp = IpAddress(strIpAddress);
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

	CommonMenuFoundation::drawUI_background();

	m_mineralMadness->render();

	m_playButton->render();
	m_sandboxButton->render();
	m_settingsButton->render();
	m_controlsButton->render();
	//m_feedbackButton->render();
#if DEV_MODE
	m_testingStateButton->render();
	m_editorStateButton->render();
#endif
	m_exitButton->render();

	if (m_drawIpInput)
	{
		m_ipInput->render();
	}
	m_serverListDropDown->render();

	disconnectedPopup->render();

	CommonMenuFoundation::drawUI_cursor();

	Graphics2D::EndDraw();
}

void StartUIState::play()
{
	Client::getInstance()->m_networkActive = false;
}

void StartUIState::pause()
{
}

void StartUIState::restart()
{
}
