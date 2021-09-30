#include "pch.h"
#include "Server.h"

int main()
{
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);

	// random seed
	srand(1337);
	for (size_t i = 0; i < 1000; i++)
	{
		std::cout << rand() % 1000 << std::endl;
	}

	std::cout << "Server initializing..." << std::endl;

	std::shared_ptr<Server> m_server(new Server);

	std::cout << "Initializing complete!" << std::endl;

	std::cout << "Listening..." << std::endl;
	while (m_server->IsAlive())
	{
		m_server->run();
		// m_server->Listen() or something like that.

	}
}
