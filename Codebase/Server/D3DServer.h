#pragma once
#include "Timer.h"
#include "Events.h"
#include "IOHandler.h"
#include "Server.h"
#include "SimpleDirectX.h"
#include "ShaderSet.h"
#include "StateStack.h"

class D3DServer
{
private:
	// --- PRIVATE VARIABLES ---
	// Window
	HWND m_hMainWnd = nullptr; // main window handle
	UINT m_clientWidth = 0, m_clientHeight = 0;
	std::wstring m_MainWndCaption = L"Mineral Madness server";

	Server m_server;

	Timer m_timer;

	//Temporary! REMOVE ME!
	bool m_netWorking = false;

private: // --- PRIVATE FUNCTIONS ---

	/* Setup application window */
	HWND initWindow(HINSTANCE hInstance, UINT clientWidth, UINT clientHeight);

	/* Displays imgui window for changing window settings */
	void imgui_properties();

public: // --- PUBLIC FUNTIONS ---

	/* Returns window handle */
	HWND getHandle() const;

	/* Run game loop, returns exit code */
	int run();

	/* Setup application window and other singeltons */
	bool initilize(HINSTANCE hInstance, UINT clientWidth = 1280, UINT clientHeight = 720);
	void shutdown();

	D3DServer();
	~D3DServer();
};

