#include <iostream>
#include "D3DGame.h"
#include "Graphics.h"

#include <hidusage.h>
#ifndef HID_USAGE_PAGE_GENERIC
#define HID_USAGE_PAGE_GENERIC ((USHORT)0x01)
#endif
#ifndef HID_USAGE_GENERIC_MOUSE
#define HID_USAGE_GENERIC_MOUSE ((USHORT)0x02)
#endif

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow) {
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);

	// random seed
	srand((unsigned int)time(NULL));

	D3DGame game;
	if (!FAILED(game.initilize(hInstance, 1280, 720))) {
		// high definition mouse input
		RAWINPUTDEVICE Rid[1];
		Rid[0].usUsagePage = HID_USAGE_PAGE_GENERIC;
		Rid[0].usUsage = HID_USAGE_GENERIC_MOUSE;
		Rid[0].dwFlags = RIDEV_INPUTSINK;
		Rid[0].hwndTarget = game.getHandle();
		RegisterRawInputDevices(Rid, 1, sizeof(Rid[0]));

		ShowWindow(game.getHandle(), nCmdShow);

		return game.run();
	}
}