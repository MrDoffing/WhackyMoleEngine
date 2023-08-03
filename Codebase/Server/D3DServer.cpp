#include "pch.h"
#include "D3DServer.h"
#include "Graphics.h"
#include "Profiler.h"
#include "steam_gameserver.h"

extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK WindProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	ImGui_ImplWin32_WndProcHandler(hWnd, message, wParam, lParam);

	if (IO::get()->handleWindowEvent(message, wParam, lParam));
	else 
	{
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
	}

	return DefWindowProc(hWnd, message, wParam, lParam);
}

HWND D3DServer::initWindow(HINSTANCE hInstance, UINT clientWidth, UINT clientHeight)
{
	m_clientWidth = clientWidth;
	m_clientHeight = clientHeight;

	LPCWSTR className = L"D3DApplication";
	// Define window style
	WNDCLASSEX wcex = { 0 };
	wcex.cbSize = sizeof(WNDCLASSEX);
	wcex.style = CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc = WindProc;
	wcex.hInstance = hInstance;
	wcex.lpszClassName = className;
	if (!RegisterClassEx(&wcex))
		return nullptr;

	RECT rc = { 0, 0, (LONG)clientWidth, (LONG)clientHeight };
	AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);

	// Create the window
	bool showTopBorder = true;
	HWND handle = CreateWindow(
		className,
		m_MainWndCaption.c_str(),
		WS_OVERLAPPEDWINDOW,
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

void D3DServer::imgui_properties()
{
}

HWND D3DServer::getHandle() const
{
	return m_hMainWnd;
}

int D3DServer::run()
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
			Profiler::start("Game Loop");
			m_timer.update();
			double dt = m_timer.getDt();

			IO::get()->update();
			Profiler::getInstance()->update(dt);

			SteamGameServer_RunCallbacks();

			/* -- Update -- */
			Profiler::start("Update");
			// start imgui frame
			Profiler::start("Start ImGui frame");
			ImGui_ImplDX11_NewFrame();
			ImGui_ImplWin32_NewFrame();
			ImGui::NewFrame();
			Profiler::stop();

			// update imgui
			Profiler::start("Update imGui");
			if (ImGui::Begin("Profiler Graphs"))
			{
				Profiler::getInstance()->imgui_graphs();
			}
			ImGui::End();
			if (ImGui::Begin("Profiler Timings"))
			{
				Profiler::getInstance()->imgui_timings();
			}
			ImGui::End();
			Profiler::stop();
			Profiler::stop();

			//Update server
			Profiler::start("Server run");
			m_server.run(dt);
			Profiler::stop();

			/* -- Draw -- */
			Profiler::start("Draw");
			Profiler::start("Clear resources");
			Graphics::getInstance()->newFrameBasic();
			Profiler::stop();
			
			/* -- Draw ImGui -- */
			Profiler::start("Draw ImGui");
			Graphics::getInstance()->bindBackAndDepthBuffer(); // setup imgui rendering
			// imgui assemble draw data
			ImGui::Render();
			// imgui Render Draw data
			ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
			Profiler::stop();
			Profiler::stop();

			/* -- PRESENT -- */
			Profiler::start("Present");
			Graphics::getInstance()->present();
			Profiler::stop();

			Profiler::stop();
		}
	}

	shutdown();
	
	return (int)msg.wParam;
}

bool D3DServer::initilize(HINSTANCE hInstance, UINT clientWidth, UINT clientHeight)
{
	bool success = true;

	ErrorLogger::initilize();

	m_hMainWnd = initWindow(hInstance, clientWidth, clientHeight);

	// Singelton Init
	IO::get()->initilize(m_hMainWnd);
	IO::get()->setShowMouse(true);
	Graphics::getInstance()->initialiseBasic(m_hMainWnd);
	success &= m_server.initialize();

	return success;
}

void D3DServer::shutdown()
{
	m_server.shutdown();
}

D3DServer::D3DServer()
{
}

D3DServer::~D3DServer()
{
}
