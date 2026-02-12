#pragma once
#include "Timer.h"
#include "Events.h"
#include "IOHandler.h"

#include "SimpleDirectX.h"
#include "ShaderSet.h"
#include "StateStack.h"
#include "ScreenMode.h"
#include "NotificationHandler.h"

#include "steam_api.h"

class D3DGame : EventListener
{
private:
	// --- PRIVATE VARIABLES ---
	// Window
	HWND m_hMainWnd = nullptr; // main window handle
	std::wstring m_MainWndCaption = L"Mineral Madness";

	ScreenMode m_previousScreenMode = ScreenMode::Screen_Windowed;

	Timer m_timer;
	NotificationHandler m_notificationHandler;
	StateStack m_stateStack = StateStack("Main");

private: // --- PRIVATE FUNCTIONS ---

	void onEvent(const Event* e) override;

	/* Setup application window */
	HWND initWindow(HINSTANCE hInstance, UINT clientWidth, UINT clientHeight);

	/* Displays imgui window for changing window settings */
	void imgui_properties();

	// --- STEAM FUNCTIONS ---
	STEAM_CALLBACK(D3DGame, OnGameOverlayActivated, GameOverlayActivated_t);

public: // --- PUBLIC FUNTIONS ---

	/* Returns window handle */
	HWND getHandle() const;

	/* Run game loop, returns exit code */
	int run();

	/* Setup application window and other singeltons */
	bool initialize(HINSTANCE hInstance, UINT clientWidth = 1280, UINT clientHeight = 720);
	void shutdown();

	D3DGame();
	~D3DGame();
};

