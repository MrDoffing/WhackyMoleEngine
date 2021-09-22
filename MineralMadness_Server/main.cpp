#include "pch.h"
#include "Server.h"

int main()
{
	ThreadPool* tp = ThreadPool::getInstance();
	std::vector<int> bar;
	std::mutex mux;

	for (size_t i = 0; i < 1000; i++)
	{
		tp->queue([&bar, &mux] {
			int foo = 1;
			for (size_t i = 0; i < 200000; i++)
			{
				foo++;
			}
			foo = 1;
			mux.lock();
			bar.push_back(foo);
			mux.unlock();
			});
	}
	tp->WaitForAll();
	std::cout << std::endl;
	for (size_t i = 0; i < 100; i++)
	{
		tp->queue([&bar, &mux] {
			int foo = 0;
			mux.lock();
			bar.push_back(0);
			mux.unlock();
			});
	}
	tp->WaitForAll();
	for (size_t i = 0; i < bar.size(); i++)
	{
		std::cout << bar.at(i);
	}
	std::cout << std::endl;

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
