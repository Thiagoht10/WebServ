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
    CGISocket::CGISocket(const ServerConfig& config, int socketFd)
        : ASocket(CGI_SOCKET, config) {}
    CGISocket::~CGISocket() {}
    void CGISocket::handleEvent(SocketManager &manager, uint32_t events)
    {(void)manager;(void)events;}
}
