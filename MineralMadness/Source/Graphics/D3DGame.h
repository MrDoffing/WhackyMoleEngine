#pragma once
#include <windows.h>
#include <WRL/client.h>
#include "_DX11.h"
#include "_SimpleMath.h"
#include "_ImGui.h"
#include "Timer.h"
#include "Events.h"
#include "IOHandler.h"

class D3DGame : EventListener
{
private:
	// --- PRIVATE VARIABLES ---
	// Window
	HINSTANCE m_hAppInst; // application instance handle
	HWND m_hMainWnd; // main window handle
	UINT m_4xMsaaQuality; // quality level of 4X MSAA
	bool mEnable4xMsaa = false;
	UINT m_clientWidth, m_clientHeight;
	std::wstring m_MainWndCaption = L"D3D11 Game";

	Timer m_timer;

private:
	// --- PRIVATE FUNCTIONS ---

	HWND initWindow(HINSTANCE hInstance, UINT clientWidth, UINT clientHeight);

	void resizeWindow(UINT width, UINT height);

	void onEvent(const Event* e);
public:
	// --- PUBLIC FUNTIONS ---
	HWND getHandle() const;
	UINT getClientWidth() const;
	UINT getClientHeight() const;

	int run();

	void initilize(HINSTANCE hInstance, UINT clientWidth = 1280, UINT clientHeight = 720);

	D3DGame();
	~D3DGame();

};

