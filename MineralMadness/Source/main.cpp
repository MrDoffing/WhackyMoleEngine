#include "pch.h"
#include "D3DGame.h"
#include "Graphics.h"
#include "MarchingCubeHandler.h"
#include "Timer.h"
#include "Localization.h"
#include "ErrorLogger.h"

//Should fix the issue with the wrong GPU being used
extern "C" {
	__declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001;
	__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

#ifndef HID_USAGE_PAGE_GENERIC
#define HID_USAGE_PAGE_GENERIC ((USHORT)0x01)
#endif
#ifndef HID_USAGE_GENERIC_MOUSE
#define HID_USAGE_GENERIC_MOUSE ((USHORT)0x02)
#endif

int WINAPI wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPWSTR lpCmdLine, _In_ int nCmdShow)
{
	// Steam Breakpad crash handler setup (must be before SteamAPI_Init)
	// This works for 64-bit applications (unlike the old Steam Error Reporting API)
	// Use static storage to ensure string pointers remain valid for Steam API
	static std::string g_breakpadComment;
	static auto BreakpadPreMinidumpCallback = [](void* /*context*/)
	{
		// Get accumulated errors from ErrorLogger and include in minidump
		// This ensures runtime errors are captured in crash reports
		// Use static storage to ensure the string persists for Steam to read
		static std::string errorInfo;
		static std::string buildInfo;
		static std::string fullComment;
		
		errorInfo = ErrorLogger::getAccumulatedErrorsForSteam();
		buildInfo = std::string("MineralMadness | build=") + __DATE__ + " " + __TIME__;
		fullComment = buildInfo + "\n" + errorInfo;
		SteamAPI_SetMiniDumpComment(fullComment.c_str());
	};

	// Initialize Breakpad crash handler (64-bit compatible)
	SteamAPI_UseBreakpadCrashHandler("MineralMadness", __DATE__, __TIME__, false, nullptr, BreakpadPreMinidumpCallback);
	
	// Set initial comment (use static storage to ensure pointer remains valid)
	g_breakpadComment = std::string("MineralMadness | build=") + __DATE__ + " " + __TIME__;
	SteamAPI_SetMiniDumpComment(g_breakpadComment.c_str());

	// Memory leak check (Debug builds only - slows down Release)
#ifdef _DEBUG
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif

	// random seed
	srand((unsigned int)time(NULL));

	D3DGame game;
	if (!game.initialize(hInstance, 1280, 720))
		return 1; // failed initializing game
	// high definition mouse input
	RAWINPUTDEVICE Rid[1];
	Rid[0].usUsagePage = HID_USAGE_PAGE_GENERIC;
	Rid[0].usUsage = HID_USAGE_GENERIC_MOUSE;
	Rid[0].dwFlags = RIDEV_INPUTSINK;
	Rid[0].hwndTarget = game.getHandle();
	RegisterRawInputDevices(Rid, 1, sizeof(Rid[0]));

	ShowWindow(game.getHandle(), nCmdShow);

	//MarchingCubeHandler::benchMark();
	return game.run();
}