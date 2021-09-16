#include "pch.h"
#include "D3DGame.h"
#include "AudioController.h"
#include "Graphics.h"
#include "ErrorLogger.h"


extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	if (ImGui_ImplWin32_WndProcHandler(hWnd, message, wParam, lParam))
		return true;

	if (Graphics::IsImGuiInitilized())
	{
		ImGuiIO* io = &ImGui::GetIO();
		if (io != nullptr && !io->WantCaptureKeyboard && !io->WantCaptureMouse)
			IO::get()->handleWindowEvent(message, wParam, lParam);
	}

	switch (message)
	{
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	case WM_ACTIVATEAPP:
		WinActivateAppEvent event;
		event.dispatch();
		break;
	}

	return DefWindowProc(hWnd, message, wParam, lParam);
}

HWND D3DGame::initWindow(HINSTANCE hInstance, UINT clientWidth, UINT clientHeight)
{
	m_clientWidth = clientWidth;
	m_clientHeight = clientHeight;

	LPCWSTR className = L"D3DApplication";
	// Define window style
	WNDCLASS wc = { 0 };
	wc.style = CS_OWNDC;
	wc.lpfnWndProc = WndProc;
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
	wc.lpszClassName = className;
	RegisterClass(&wc);

	RECT rc = { 0, 0, (LONG)clientWidth, (LONG)clientHeight };
	AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);

	// Create the window
	bool showTopBorder = true;
	HWND handle = CreateWindow(className, m_MainWndCaption.c_str(),
		WS_OVERLAPPEDWINDOW, 0, 0, rc.right - rc.left,
		rc.bottom - rc.top, nullptr, nullptr, nullptr, nullptr);

	return handle;
}

HWND D3DGame::getHandle() const
{
	return m_hMainWnd;
}

void D3DGame::initilize(HINSTANCE hInstance, UINT clientWidth, UINT clientHeight)
{
	ErrorLogger::initilize();

	m_hMainWnd = initWindow(hInstance, clientWidth, clientHeight);

	// Singelton Init
	IO::get()->initilize(m_hMainWnd);
	Graphics::getInstance()->initilize(m_hMainWnd);

	int dimSize = 32;
	m_mc.generateData_placeholderVersion(dimSize, dimSize/2.f, dimSize);
	m_mc.runMarchingCubes();
	m_mc.setScale(1/ (float)dimSize);
}

int D3DGame::run()
{
	MSG msg = { 0 };

	m_timer.reset();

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
			m_timer.update();
			double dt = m_timer.getDt();

			AudioController::getInstance()->update(dt);
			IO::get()->update();

			/* -- Update -- */
			// Temp Marching cube stuff
			if (IO::keyDown(Keyboard::Keys::B))
			{
				float x = RandomFloat(0.0f, 1.0f);
				float y = RandomFloat(0.0f, 1.0f);
				float z = RandomFloat(0.0f, 1.0f);
				float strength = 4;
				m_mc.destroySphere(float3(x, y, z), strength);
			}
			m_mc.rotateY(dt * 0.7f);
			static bool firstTime = true;
			if (firstTime)
			{
				firstTime = false;
				/*m_mc.rotateX(0.6f);
				m_mc.move(float3(0, 0, 1));*/
			}

			// start imgui frame
			ImGui_ImplDX11_NewFrame();
			ImGui_ImplWin32_NewFrame();
			ImGui::NewFrame();

			imgui_properties(); // remove if in the way
			Graphics::getInstance()->imgui_properties_settings(); // remove if in the way
			Graphics::getInstance()->imgui_properties_cameras(); // remove if in the way

			/* -- Draw -- */
			Graphics::getInstance()->newFrame();
			m_mc.draw();
			Graphics::getInstance()->drawPipelineStates();

			Graphics::getInstance()->bindBackAndDepthBuffer(); // setup imgui rendering
			// imgui assemble draw data
			ImGui::Render();
			// imgui Render Draw data
			ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
			// Present
			Graphics::getInstance()->present();
		}
	}
	return (int)msg.wParam;
}

void D3DGame::resizeWindow(UINT width, UINT height)
{
	m_clientWidth = width;
	m_clientHeight = height;
	Graphics::getInstance()->resize(width, height);
}

void D3DGame::onEvent(const Event* e)
{
	Graphics* g = Graphics::getInstance();
	EventID id = e->getID();
	if (WinResizeEvent::getEventID() == id)
	{
		const WinResizeEvent* v = static_cast<const WinResizeEvent*>(e);
		resizeWindow(v->width, v->height);
	}
	else if (WinModeBorderlessEvent::getEventID() == id)
	{
		g->setScreenMode(m_hMainWnd, ScreenMode::Screen_Borderless, m_clientWidth, m_clientHeight);
	}
	else if (WinModeWindowedEvent::getEventID() == id)
	{
		g->setScreenMode(m_hMainWnd, ScreenMode::Screen_Windowed, m_clientWidth, m_clientHeight);
	}
	else if (WinModeFullscreenEvent::getEventID() == id)
	{
		g->setScreenMode(m_hMainWnd, ScreenMode::Screen_Fullscreen, m_clientWidth, m_clientHeight);
	}
	else if (WinActivateAppEvent::getEventID() == id)
	{
		// Alt+Tab, disables fullscreen in swapchain.
		// When the application regains focus it should enable fullscreen again
		if (g->getScreenMode() == ScreenMode::Screen_Fullscreen && !g->isFullscreen())
			g->setFullscreen(true);
	}
}

void D3DGame::imgui_properties()
{
	static int winWidth = Graphics::getInstance()->getScreenSize().x, winHeight = Graphics::getInstance()->getScreenSize().y;
	if (ImGui::Begin("Window Settings", NULL, ImGuiWindowFlags_AlwaysAutoResize))
	{
		XMINT2 screenSize = Graphics::getInstance()->getScreenSize();
		XMINT2 windowSize = Graphics::getInstance()->getWindowSize();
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
			WinModeFullscreenEvent event;
			event.dispatch();
		}
		if (ImGui::Button("Borderless"))
		{
			WinModeBorderlessEvent event;
			event.dispatch();
		}
		if (ImGui::Button("Windowed"))
		{
			WinModeWindowedEvent event;
			event.dispatch();
		}
	}
	ImGui::End();
}

D3DGame::D3DGame()
{
	EventListener::attach<WinResizeEvent>();
	EventListener::attach<WinModeBorderlessEvent>();
	EventListener::attach<WinModeWindowedEvent>();
	EventListener::attach<WinModeFullscreenEvent>();
	EventListener::attach<WinActivateAppEvent>();
}

D3DGame::~D3DGame() { }
