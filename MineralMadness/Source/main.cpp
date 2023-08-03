#include "pch.h"
#include "D3DGame.h"
#include "Graphics.h"
#include "MarchingCubeHandler.h"
#include "Timer.h"
#include "steam_api.h"

#ifndef HID_USAGE_PAGE_GENERIC
#define HID_USAGE_PAGE_GENERIC ((USHORT)0x01)
#endif
#ifndef HID_USAGE_GENERIC_MOUSE
#define HID_USAGE_GENERIC_MOUSE ((USHORT)0x02)
#endif

int WINAPI wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPWSTR lpCmdLine, _In_ int nCmdShow)
{
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);

	// random seed
	srand((unsigned int)time(NULL));

	// SteamAPI setup
	if (SteamAPI_RestartAppIfNecessary(k_uAppIdInvalid))
	{
		// if Steam is not running or the game wasn't started through Steam, SteamAPI_RestartAppIfNecessary starts the 
		// local Steam client and also launches this game again.

		// Once you get a public Steam AppID assigned for this game, you need to replace k_uAppIdInvalid with it and
		// removed steam_appid.txt from the game depot.

		return false;
	}
	if (!SteamAPI_Init())
	{
		std::cout << "Fatal Error: Steam must be running to play this game (SteamAPI_Init() failed)." << std::endl;
		return false;
	}
	// Ensure that the user has logged into Steam. This will always return true if the game is launched
	// from Steam, but if Steam is at the login prompt when you run your game from the debugger, it
	// will return false.
	if (!SteamUser()->BLoggedOn())
	{
		std::cout << "Fatal Error: Steam user must be logged in to play this game (SteamUser()->BLoggedOn() returned false)." << std::endl;
		return false;
	}

	D3DGame game;
	if (!game.initilize(hInstance, 1280, 720))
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