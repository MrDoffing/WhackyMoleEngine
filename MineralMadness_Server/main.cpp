#include <iostream>
#include "Server.h"

int main()
{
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
