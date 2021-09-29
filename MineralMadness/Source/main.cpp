#include "pch.h"
#include "D3DGame.h"
#include "Graphics.h"
#include "MarchingCubeHandler.h"
#include "L_System.h"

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

	D3DGame game;
	game.initilize(hInstance, 1280, 720);
	// high definition mouse input
	RAWINPUTDEVICE Rid[1];
	Rid[0].usUsagePage = HID_USAGE_PAGE_GENERIC;
	Rid[0].usUsage = HID_USAGE_GENERIC_MOUSE;
	Rid[0].dwFlags = RIDEV_INPUTSINK;
	Rid[0].hwndTarget = game.getHandle();
	RegisterRawInputDevices(Rid, 1, sizeof(Rid[0]));

	ShowWindow(game.getHandle(), nCmdShow);


	L_System sys;
	sys.createBasicRuleSet();
	sys.setSentence("IIQ");

	std::cout << "Gen " << 0 << ": " << sys.getSentence() << std::endl;
	for (size_t i = 1; i < 8; i++)
	{
		sys.runIteration();
		std::cout << "Gen " << i << ": " << sys.getSentence() << std::endl;
	}

	//MarchingCubeHandler::benchMark();
	return game.run();
}