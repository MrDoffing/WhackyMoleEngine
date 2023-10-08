#include "pch.h"
#include "D3DGame.h"
#include "Graphics.h"
#include "MarchingCubeHandler.h"
#include "Timer.h"

#ifndef HID_USAGE_PAGE_GENERIC
#define HID_USAGE_PAGE_GENERIC ((USHORT)0x01)
#endif
#ifndef HID_USAGE_GENERIC_MOUSE
#define HID_USAGE_GENERIC_MOUSE ((USHORT)0x02)
#endif

void receiveTest(sf::TcpSocket& receiver) {
	sf::Packet packet;
	sf::Socket::Status status = receiver.receive(packet);
	switch (status)
	{
	case sf::Socket::Done:
		break;
	case sf::Socket::NotReady:
		break;
	case sf::Socket::Partial:
		break;
	case sf::Socket::Disconnected:
		break;
	case sf::Socket::Error:
		break;
	default:
		break;
	}
	printf("Receive Status %i\n", status);
}
void acceptTest(sf::TcpListener* receiver) {
	sf::TcpSocket soc;
	sf::Socket::Status status = receiver->accept(soc);
	switch (status)
	{
	case sf::Socket::Done:
		break;
	case sf::Socket::NotReady:
		break;
	case sf::Socket::Partial:
		break;
	case sf::Socket::Disconnected:
		break;
	case sf::Socket::Error:
		break;
	default:
		break;
	}
	printf("Accept Status %i\n", status);
}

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

	//Timer tim;

	//sf::TcpListener listener;
	//listener.listen(25567);
	//std::thread listenThread(acceptTest, &listener);

	//while (true)
	//{
	//	tim.update();
	//	if (tim.getTimePassed() > 3) {
	//		printf("listener closed\n");
	//		listener.close();
	//		listenThread.join();
	//		break;
	//	}
	//}

	//sf::TcpSocket receiver;
	//receiver.connect(sf::IpAddress(192, 168, 0, 224), 25567);
	//std::thread receiveThread(receiveTest, std::ref(receiver));
	//while (true)
	//{
	//	tim.update();
	//	if (tim.getTimePassed() > 3) {
	//		printf("receiver closed\n");
	//		receiver.disconnect();
	//		receiveThread.join();
	//		break;
	//	}
	//}


	//MarchingCubeHandler::benchMark();
	return game.run();
}