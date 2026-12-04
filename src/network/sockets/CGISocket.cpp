#include "SocketManager.hpp"
#include "CGISocket.hpp"
#include "ServerConfig.hpp"
#include <netdb.h>
#include <iostream>

namespace
{
}

namespace webserv
{
    CGISocket::CGISocket(ServerConfig& config, int socketFd)
        : ASocket(CGI_SOCKET, config) {(void)socketFd;}
    CGISocket::~CGISocket() {}
    void CGISocket::handleEvent(SocketManager &manager, uint32_t events)
    {(void)manager;(void)events;}
    std::ostream & CGISocket::print(std::ostream & o) const
    {
        return o
            << "CGISocket:" << std::endl
            << " _type: " << _type << std::endl
            << "_socketFd: " << _socketFd << std::endl;
    }
}
