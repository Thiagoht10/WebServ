#include "ASocket.hpp"
#include "ServerConfig.hpp"
#include <iostream>
#include <unistd.h>
#include <sys/epoll.h>

namespace
{
}

namespace webserv
{
    ASocket::ASocket(const ServerConfig& config, SocketType type, int socketFd)
        : _config(&config), _type(type), _socketFd(socketFd)
    {
        _event.events = 0;
        _event.data.ptr = this;
    }
    ASocket::~ASocket() {close(_socketFd);}

    const ServerConfig* ASocket::getConfig() const {return _config;}
    SocketType          ASocket::getType() const {return _type;}
    int                 ASocket::getFd() const {return _socketFd;}
    struct epoll_event& ASocket::getEvent() {return _event;}
    
    std::ostream & operator<<(std::ostream & o, const ASocket & i)
    {
        return o
            << "_socketFd: " << i.getFd()
            << " _type: " << i.getType();
    }
}
