#include "Webserv.hpp"
#include <exception>
#include <iostream>
#include <cstring>

void main_loop(webserv::Webserv &data);

int main(int argc, char *argv[])
{
    if (argc > 2)
    {
        std::cerr << "Usage: " << argv[0] << " [config_file]" << std::endl;
        return 1;
    }
    try
    {
        webserv::Webserv data(argc == 2 ? argv[1] : "config/default.conf");
        std::cout << data << std::endl;//
        while (1)
        {
            main_loop(data);
            std::cout << data << std::endl;//
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}

void main_loop(webserv::Webserv &data)
{
    static struct epoll_event events[10];
    webserv::ASocket* socket;
    int n;

    try
    {
        if ((n = epoll_wait(data.epollfd, events, 10, -1)) == -1)
            throw std::runtime_error("Epoll_wait error: " + std::string(strerror(errno)));
        for (int i = 0; i < n; i++)
        {
            socket = static_cast<webserv::ASocket*>(events[i].data.ptr);
            socket->handleEvent(data, events[i].events);
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "Main Loop Error: " << e.what() << std::endl; //just warns
        // throw std::runtime_error("Main Loop Error: " + std::string(e.what())); //interrupts
    }
}

