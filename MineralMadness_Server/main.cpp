#include "pch.h"
#include "Server.h"

int main()
{
	ThreadPool* tp = ThreadPool::getInstance();
	int foo = 1;

	for (size_t i = 0; i < 12; i++)
	{
		tp->queue([&foo] {
			for (size_t i = 0; i < 200000; i++)
			{
				foo += (((i % 2) * 2) - 1);
			}
			std::cout << foo << std::endl;
			});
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
