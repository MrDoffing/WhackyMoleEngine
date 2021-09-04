#pragma once
#include <windows.h>
#include <WRL/client.h>
#include "_DX11.h"
#include "_SimpleMath.h"
#include "_ImGui.h"
#include "Timer.h"
#include "Events.h"
#include "IOHandler.h"

#include "SimpleDirectX.h"
#include "ShaderSet.h"

class D3DGame : EventListener
{
private:
	// --- PRIVATE VARIABLES ---
	// Window
	HWND m_hMainWnd; // main window handle
	UINT m_clientWidth = 0, m_clientHeight = 0;
	std::wstring m_MainWndCaption = L"Mineral Madness";

	Timer m_timer;

private:
	// --- PRIVATE FUNCTIONS ---

	HWND initWindow(HINSTANCE hInstance, UINT clientWidth, UINT clientHeight);

	void resizeWindow(UINT width, UINT height);

	void onEvent(const Event* e);

	void imgui_changeSettings();
public:
	// --- PUBLIC FUNTIONS ---
	HWND getHandle() const;

	int run();

	void initilize(HINSTANCE hInstance, UINT clientWidth = 1280, UINT clientHeight = 720);

	D3DGame();
	~D3DGame();

};

