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
    ASocket::ASocket(SocketType type, ServerConfig& config)
        : _type(type), _config(&config), _socketFd(-1)
    {
        _event.events = 0;
        _event.data.ptr = this;
    }
    ASocket::~ASocket() {close(_socketFd);}

    SocketType          ASocket::getType() const {return _type;}
    ServerConfig*       ASocket::getConfig() const {return _config;}
    int                 ASocket::getFd() const {return _socketFd;}
    struct epoll_event& ASocket::getEventRef() {return _event;}

    std::ostream & ASocket::print(std::ostream & o) const
    {
        return o
            << "ASocket:" << std::endl
            << " _type: " << _type << std::endl
            << "_socketFd: " << _socketFd << std::endl;
    }
    std::ostream & operator<<(std::ostream & o, const ASocket & i)
        {return i.print(o);}
}
