#include "pch.h"
#include "D3DGame.h"
#include "AudioController.h"
#include "Graphics.h"
#include "ErrorLogger.h"
#include "States.h"
#include "Network.h"
#include "FontLoader.h"
#include "ThreadPool.h"
#include "Profiler.h"
#include "GPUProfiler.h"
#include "MeshRepository.h"
#include "AnimationRepository.h"
#include "GPUProfiler.h"
#include "GamePadHandler.h"
#include "Settings.h"
#include "SoundLab.h"
#include "AudioDebug.h"
#include "SoundEntityManager.h"
#include "AudioRepository.h"

extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	ImGui_ImplWin32_WndProcHandler(hWnd, message, wParam, lParam);

	if (IO::get()->handleWindowEvent(message, wParam, lParam));
	else
	{
		UINT width, height;
		UINT state;
		switch (message)
		{
		case WM_DESTROY:
			PostQuitMessage(0);
			break;
		case WM_SIZE:
			// resize swapchain
			width = LOWORD(lParam);
			height = HIWORD(lParam);
			Graphics::getInstance()->resize(width, height);
			break;
		case WM_ACTIVATE:
			state = LOWORD(wParam);
			if (state) // if activate
			{
				WinActivateAppEvent event;
				event.dispatch();
			}
			break;
		}
	}

	return DefWindowProc(hWnd, message, wParam, lParam);
}

HWND D3DGame::initWindow(HINSTANCE hInstance, UINT clientWidth, UINT clientHeight)
{
	LPCWSTR className = L"D3DApplication";
	// Define window style
	WNDCLASSEX wcex = { 0 };
	wcex.cbSize = sizeof(WNDCLASSEX);
	wcex.style = CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc = WndProc;
	wcex.hInstance = hInstance;
	wcex.lpszClassName = className;

	// Load custom window icon from crystals.ico
	HICON hIcon = (HICON)LoadImage(nullptr, L"crystals.ico", IMAGE_ICON, 0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE);
	HICON hIconSm = (HICON)LoadImage(nullptr, L"crystals.ico", IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_LOADFROMFILE);
	wcex.hIcon = hIcon ? hIcon : LoadIcon(nullptr, IDI_APPLICATION);
	wcex.hIconSm = hIconSm ? hIconSm : LoadIcon(nullptr, IDI_APPLICATION);

	if (!RegisterClassEx(&wcex))
		return nullptr;

	DWORD windowStyle = WS_OVERLAPPEDWINDOW;
	RECT rc = { 0, 0, (LONG)clientWidth, (LONG)clientHeight };
	AdjustWindowRect(&rc, windowStyle, FALSE);

	// Create the window
	bool showTopBorder = true;
	HWND handle = CreateWindow(
		className,
		m_MainWndCaption.c_str(),
		windowStyle,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		rc.right - rc.left,
		rc.bottom - rc.top,
		nullptr,
		nullptr,
		hInstance,
		nullptr);

	return handle;
}

HWND D3DGame::getHandle() const
{
	return m_hMainWnd;
}

bool D3DGame::initialize(HINSTANCE hInstance, UINT clientWidth, UINT clientHeight)
{
	ErrorLogger::initialize();

	m_hMainWnd = initWindow(hInstance, clientWidth, clientHeight);

	// Singelton Init
	IO::get()->initialize(m_hMainWnd);
	GP::getInstance()->initialize();
	Graphics::getInstance()->initialize(m_hMainWnd);
	FontLoader::getInstance()->initialize();
	AudioController::getInstance()->initialize();

	Settings::loadAllSettingsJson();

	// SteamAPI setup
	if (SteamAPI_RestartAppIfNecessary(k_uAppIdInvalid))
	{
		// if Steam is not running or the game wasn't started through Steam, SteamAPI_RestartAppIfNecessary starts the 
		// local Steam client and also launches this game again.

		// Once you get a public Steam AppID assigned for this game, you need to replace k_uAppIdInvalid with it and
		// removed steam_appid.txt from the game depot.

		return false;
	}

	if (SteamAPI_Init())
	{
		// Ensure that the user has logged into Steam. This will always return true if the game is launched
		// from Steam, but if Steam is at the login prompt when you run your game from the debugger, it
		// will return false.
		if (SteamUser()->BLoggedOn())
		{
			SteamNetworkingSockets()->InitAuthentication(); // needed to connect to server
			Network::getInstance()->m_steamConnected = true;
		}	
		else
			ErrorLogger::logError("Fatal Error: Steam user must be logged in to play this game (SteamUser()->BLoggedOn() returned false).");
	}
	else
		ErrorLogger::logError("Fatal Error: Steam must be running to play this game (SteamAPI_Init() failed).");
	
	// Initialize localization system
	try {
		Localization::getInstance().initialize();
	}
	catch (const std::exception& e) {
		ErrorLogger::logError(e.what());
	}

	Network::getInstance()->getStatsManager().requestCurrentStats(); // request steam user stats

	return true;
}

void D3DGame::shutdown()
{
	// Shutdown the SteamAPI
	SteamAPI_Shutdown();
}

int D3DGame::run()
{
	MSG msg = { 0 };

	m_timer.reset();

	m_stateStack.push<MenuState>();
	//m_stateStack.push<LobbyUIState>();

	bool showGraphs = false;
	bool showTimings = false;
	bool showNetworkStats = false;
	bool showRendering = false;
	bool showGamePadSettings = false;
	bool showPvdConnctor = false;
	bool showSoundLab = false;
	bool showAudioLogger = false;
	bool showAudioSystem = false;
	bool showSoundEntityEditor = false;
	bool showGroupManager = false;
	bool showUserStatsManager = false;

	while (msg.message != WM_QUIT)
	{
		// Handle Messages
		if (PeekMessage(&msg, 0, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		// Game Loop
		else
		{
			Profiler::start("Game Loop");
			Profiler::getInstance()->benchmarkStartTimeStamp("Game Loop");
			m_timer.update();
			float dt = (float)m_timer.getDt();

			//Steam API Callbacks
			SteamAPI_RunCallbacks();

			/* -- Update -- */
			Profiler::start("Update");
			Profiler::getInstance()->benchmarkStartTimeStamp("Update");
			Profiler::start("Sound Entity Manager");
			SoundEntityManager::update(dt);
			Profiler::stop(); // Sound Entity Manager
			Profiler::start("Audio Controller update");
			AudioController::getInstance()->update(dt);
			Profiler::stop();
			IO::get()->update();
			GP::getInstance()->update(dt);
			m_notificationHandler.update(dt);

#if DEV_MODE
			Profiler::getInstance()->update(dt);
			GPUProfiler::getInstance()->update(dt);
#endif

			MeshRepository::getInstance()->update(dt);
			AnimationRepository::getInstance()->update(dt);
			TextureRepository::getInstance()->update(dt);
			AudioRepository::getInstance()->update(dt);
			SoundEntityRepository::getInstance()->update(dt);

			// start imgui frame
			Profiler::start("Start ImGui frame");
			lockDC();
			ImGui_ImplDX11_NewFrame();
			ImGui_ImplWin32_NewFrame();
			ImGui::NewFrame();
			unlockDC();
			Profiler::stop();

			// update active state
			Profiler::start("Update state");
			m_stateStack.update(dt);
			Profiler::stop();

#if DEV_MODE
			// update imgui
			Profiler::start("Update imGui");
			if (IO::get()->getMouseMode() == DirectX::Mouse::Mode::MODE_ABSOLUTE)
			{
				if (ImGui::BeginMainMenuBar())
				{
					if (ImGui::BeginMenu("Window"))
					{
						imgui_properties();
						ImGui::EndMenu();
					}
					if (ImGui::BeginMenu("View"))
					{
						ImGui::Checkbox("Profiler Graphs", &showGraphs);
						ImGui::Checkbox("Profiler Timings", &showTimings);
						ImGui::Checkbox("Network Stats", &showNetworkStats);
						ImGui::Checkbox("Rendering", &showRendering);
						ImGui::Checkbox("GamePad", &showGamePadSettings);
						ImGui::Checkbox("Pvd Connector", &showPvdConnctor);
						ImGui::Checkbox("SoundLab", &showSoundLab);
						ImGui::Checkbox("Audio Logger", &showAudioLogger);
						ImGui::Checkbox("Audio System", &showAudioSystem);
						ImGui::Checkbox("Sound Entity Editor", &showSoundEntityEditor);
						ImGui::Checkbox("Group Manager", &showGroupManager);
						ImGui::Checkbox("User Stats Manager", &showUserStatsManager);
						ImGui::EndMenu();
					}
					if (ImGui::BeginMenu("Open State"))
					{
						if (ImGui::Button("Editor State")) {
							m_stateStack.push<EditorState>();
						}
						if (ImGui::Button("Testing State")) {
							m_stateStack.push<TestingState>();
						}
						ImGui::EndMenu();
					}
					ImGui::EndMainMenuBar();
				}
			}
			if (showRendering) {
				if (ImGui::Begin("Rendering Settings", &showRendering, ImGuiWindowFlags_AlwaysAutoResize))
					Graphics::getInstance()->imgui_properties_settings();
				ImGui::End();
			}
			if (showGraphs)
			{
				if (ImGui::Begin("Profiler Graphs", &showGraphs)) {
					ImGui::SetWindowSize(ImVec2(320, 670));
					Profiler::getInstance()->imgui_graphs();
				}
				ImGui::End();
			}
			if (showTimings)
			{
				if (ImGui::Begin("Profiler Timings", &showTimings, ImGuiWindowFlags_AlwaysAutoResize))
				{
					if (ImGui::BeginTabBar("##timings"))
					{
						if (ImGui::BeginTabItem("CPU Timings"))
						{
							Profiler::getInstance()->imgui_timings();
							ImGui::EndTabItem();
						}
						if (ImGui::BeginTabItem("GPU Timings"))
						{
							GPUProfiler::getInstance()->imgui_profile();
							ImGui::EndTabItem();
						}
						ImGui::EndTabBar();
					}
				}
				ImGui::End();
			}
			if (showNetworkStats) {
				if (ImGui::Begin("Network Stats"), &showNetworkStats, ImGuiWindowFlags_AlwaysAutoResize) {
					Network::getInstance()->imguiNetworkStats();
				}
				ImGui::End();
			}
			if (showGamePadSettings)
			{
				if (ImGui::Begin("GamePad Settings", &showGamePadSettings, ImGuiWindowFlags_AlwaysAutoResize))
					GP::getInstance()->imgui_properties();
				ImGui::End();
			}
			if (showPvdConnctor)
			{
				if (ImGui::Begin("Pvd Connector", &showPvdConnctor, ImGuiWindowFlags_AlwaysAutoResize))
					Physics::get()->updatePvdInterface();
				ImGui::End();
			}
			if (showSoundLab)
			{
				if (ImGui::Begin("SoundLab", &showSoundLab, ImGuiWindowFlags_AlwaysAutoResize))
				{
					static SoundLab soundLab;
					soundLab.imGuiProperties(dt);
				}
				ImGui::End();
			}
			if (showAudioLogger)
			{
				if (ImGui::Begin("Audio Logger", &showAudioLogger, ImGuiWindowFlags_AlwaysAutoResize))
				{
					AudioLogger::getInstance()->imGuiProperties();
				}
				ImGui::End();
			}
			if (showAudioSystem)
			{
				if (ImGui::Begin("Audio System", &showAudioSystem, ImGuiWindowFlags_AlwaysAutoResize))
				{
					AudioController::getInstance()->imGuiProperties(dt);
				}
				ImGui::End();
			}
			if (showSoundEntityEditor) {
				if (ImGui::Begin("Sound Entity Editor", &showSoundEntityEditor, ImGuiWindowFlags_AlwaysAutoResize))
				{
					SoundEntityManager::getInstance().imgui_soundEntityEditor();
				}
				ImGui::End();
			}
			if (showGroupManager) {
				if (ImGui::Begin("Group Manager", &showGroupManager, ImGuiWindowFlags_AlwaysAutoResize))
				{
					Network::getInstance()->getLobbyManager().imGuiProperties();
					m_notificationHandler.imGuiWindow();
				}
				ImGui::End();
			}
			if (showUserStatsManager) {
				if (ImGui::Begin("User Stats Manager", &showUserStatsManager, ImGuiWindowFlags_AlwaysAutoResize))
				{
					Network::getInstance()->getStatsManager().imguiProperties();
				}
				ImGui::End();
			}
			
			Profiler::stop();
#endif
			Profiler::stop();
			Profiler::getInstance()->benchmarkStopTimeStamp("Update");

			//Update network client
			Profiler::start("Client Network");
			Network::getInstance()->update(dt);
			Profiler::stop();

			/* -- Draw -- */
			GPUProfiler::getInstance()->beginDisjointQuery();
			GPUProfiler::start("Game Loop");
			Profiler::start("Draw");
			Profiler::getInstance()->benchmarkStartTimeStamp("Draw");
			Profiler::start("Draw 3D");
			Graphics::getInstance()->newFrame(); // clear resources
			Profiler::start("Draw Instance Pushes");
			m_stateStack.draw(); // push 3d draw calls to rendering system
			Profiler::stop();
			Profiler::start("Update Resources");
			Graphics::getInstance()->updateResources(dt); // update resources before drawing
			Profiler::stop();
			Profiler::start("Draw Pipeline States");
			Graphics::getInstance()->drawPipelineStates(); // draw 3d
			Profiler::stop();
			Profiler::stop();

			Profiler::start("Draw 2D");
			Graphics::getInstance()->bindBackAndDepthBuffer(); // setup 2d rendering
			m_stateStack.drawUI(); // draw 2d
			m_notificationHandler.draw();
			Profiler::stop();

			/* -- Draw ImGui -- */
			Profiler::start("Draw ImGui");
			Graphics::getInstance()->bindBackAndDepthBuffer(); // setup imgui rendering
			// imgui assemble draw data
			lockDC();
			ImGui::Render();
			unlockDC();
			// imgui Render Draw data
			lockDC();
			ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
			unlockDC();
			Profiler::stop();

			Profiler::stop();
			Profiler::getInstance()->benchmarkStopTimeStamp("Draw");

			/* -- PRESENT -- */
			Profiler::start("Present");
			GPUProfiler::start("Present");
			Graphics::getInstance()->present();
			GPUProfiler::stop("Present");
			Profiler::stop();

			if (m_stateStack.isEmpty()) 
			{
				MeshRepository::abortPreload();
				AnimationRepository::abortPreload();
				PostQuitMessage(0); // Push exit event to windows
			}

			Profiler::stop();
			Profiler::getInstance()->benchmarkStopTimeStamp("Game Loop");
			GPUProfiler::stop("Game Loop");
			GPUProfiler::getInstance()->endDisjointQuery();
		}
	}

	// wait for threads to be ready for exit
	MeshRepository::abortPreload();
	AnimationRepository::abortPreload();

	shutdown();

	return (int)msg.wParam;
}

void D3DGame::onEvent(const Event* e)
{
	Graphics* g = Graphics::getInstance();
	EventID id = e->getID();
	if (WinResizeEvent::getEventID() == id)
	{
		const WinResizeEvent* v = static_cast<const WinResizeEvent*>(e);
		Graphics::getInstance()->requestResize(v->width, v->height);
	}
	else if (WinModeEvent::getEventID() == id)
	{
		const WinModeEvent* v = static_cast<const WinModeEvent*>(e);
		m_previousScreenMode = g->getScreenMode(); // save previous screen mode
		g->setScreenMode(m_hMainWnd, v->mode, v->width, v->height);
	}
	else if (WinActivateAppEvent::getEventID() == id)
	{
		// Alt+Tab, disables fullscreen in swapchain.
		// When the application regains focus it should enable fullscreen again
		if (g->getScreenMode() == ScreenMode::Screen_Fullscreen && !g->isFullscreen())
		{
			RECT desktop;
			HWND hDesktop;
			hDesktop = GetDesktopWindow();
			GetWindowRect(hDesktop, &desktop);
			g->setScreenMode(m_hMainWnd, ScreenMode::Screen_Fullscreen, desktop.right, desktop.bottom);
		}
	}
	else if (WinAltEnterEvent::getEventID() == id)
	{
		ScreenMode previousScreenMode = g->getScreenMode();

		// Alt+Enter event is disabled for DXGI
		// This event is manually triggered from WM_SYSKEYDOWN event
		if (g->getScreenMode() == ScreenMode::Screen_Fullscreen || g->getScreenMode() == ScreenMode::Screen_Borderless)
		{
			DirectX::XMINT2 size = Graphics::getInstance()->getClientSize();
			g->setScreenMode(m_hMainWnd, ScreenMode::Screen_Windowed, size.x, size.y);
		}
		else if (g->getScreenMode() == ScreenMode::Screen_Windowed)
		{
			DirectX::XMINT2 size = Graphics::getInstance()->getClientSize();
			if (m_previousScreenMode == ScreenMode::Screen_Windowed)
				g->setScreenMode(m_hMainWnd, ScreenMode::Screen_Fullscreen, size.x, size.y); // if the game starts in windowed, ALT+ENTER will enter fullscreen mode as default
			else
				g->setScreenMode(m_hMainWnd, m_previousScreenMode, size.x, size.y); // enter the previous used screen mode
		}

		m_previousScreenMode = previousScreenMode;
	}
}

void D3DGame::imgui_properties()
{
	static int winWidth = Graphics::getInstance()->getScreenSize().x, winHeight = Graphics::getInstance()->getScreenSize().y;
	DirectX::XMINT2 screenSize = Graphics::getInstance()->getScreenSize();
	DirectX::XMINT2 windowSize = Graphics::getInstance()->getWindowSize();
	ImGui::Text("Screen Size: %i %i", screenSize.x, screenSize.y);
	ImGui::Text("Window Size: %i %i", windowSize.x, windowSize.y);
	ImGui::SetNextItemWidth(150);
	ImGui::InputInt("Width", &winWidth);
	ImGui::SetNextItemWidth(150);
	ImGui::InputInt("Height", &winHeight);
	if (ImGui::Button("Resize"))
	{
		WinResizeEvent event;
		event.width = winWidth;
		event.height = winHeight;
		event.dispatch();
	}
	if (ImGui::Button("Fullscreen"))
	{
		WinModeEvent event;
		event.width = winWidth;
		event.height = winHeight;
		event.mode = ScreenMode::Screen_Fullscreen;
		event.dispatch();
	}
	if (ImGui::Button("Borderless"))
	{
		RECT desktop;
		HWND hDesktop;
		hDesktop = GetDesktopWindow();
		GetWindowRect(hDesktop, &desktop);

		WinModeEvent event;
		event.width = desktop.right;
		event.height = desktop.bottom;
		event.mode = ScreenMode::Screen_Borderless;
		event.dispatch();
	}
	if (ImGui::Button("Windowed"))
	{
		WinModeEvent event;
		event.width = winWidth;
		event.height = winHeight;
		event.mode = ScreenMode::Screen_Windowed;
		event.dispatch();
	}
}

void D3DGame::OnGameOverlayActivated(GameOverlayActivated_t* pCallback)
{
	if (pCallback->m_bActive)
		printf("Steam overlay activated\n");
	else
		printf("Steam overlay disabled\n");
}

D3DGame::D3DGame()
{
	EventListener::attach<WinResizeEvent>();
	EventListener::attach<WinModeEvent>();
	EventListener::attach<WinActivateAppEvent>();
	EventListener::attach<WinAltEnterEvent>();
}

D3DGame::~D3DGame() 
{
	
}
