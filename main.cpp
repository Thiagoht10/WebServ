#include "ServerConfig.hpp"
#include "SocketManager.hpp"
#include <exception>
#include <iostream>

int main(int argc, char *argv[])
{
    if (argc > 2)
    {
        std::cerr << "Usage: " << argv[0] << " [config_file]" << std::endl;
        return 1;
    }
    try
    {
        webserv::ConfigLoader loader;
        std::vector<webserv::ServerConfig> serversConfigs;
        webserv::SocketManager manager;
        
        serversConfigs = loader.load(argc == 2 ? argv[1] : "config/default.conf");
        manager.create_lis_sockets(serversConfigs);
        signal(SIGCHLD, webserv::SocketManager::handle_sigChld);

        std::cout << "Initial State:" << std::endl;//
        std::cout << manager << std::endl;//
        while (!manager.isEmpty())
        {
            std::cout << "Calling handleEvents:" << std::endl;//
            manager.handleEvents();
            std::cout << "Present State:" << std::endl;//
            std::cout << manager << std::endl;//
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Critical Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
