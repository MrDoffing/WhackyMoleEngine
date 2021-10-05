#pragma once
#include "Timer.h"
#include "Events.h"
#include "IOHandler.h"

#include "SimpleDirectX.h"
#include "ShaderSet.h"
#include "StateStack.h"

class D3DGame : EventListener
{
private:
	// --- PRIVATE VARIABLES ---
	// Window
	HWND m_hMainWnd = nullptr; // main window handle
	UINT m_clientWidth = 0, m_clientHeight = 0;
	std::wstring m_MainWndCaption = L"Mineral Madness";

	Timer m_timer;

	StateStack m_stateStack = StateStack("Main");	

	//Should be moved or removed later
	bool m_netWorking = false;

private: // --- PRIVATE FUNCTIONS ---

	void onEvent(const Event* e) override;

	/* Setup application window */
	HWND initWindow(HINSTANCE hInstance, UINT clientWidth, UINT clientHeight);

	/* Changes application window size */
	void resizeWindow(UINT width, UINT height);

	/* Displays imgui window for changing window settings */
	void imgui_properties();

public: // --- PUBLIC FUNTIONS ---

	/* Returns window handle */
	HWND getHandle() const;

	/* Run game loop, returns exit code */
	int run();

	/* Setup application window and other singeltons */
	void initilize(HINSTANCE hInstance, UINT clientWidth = 1280, UINT clientHeight = 720);

	D3DGame();
	~D3DGame();
};

