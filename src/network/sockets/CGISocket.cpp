#include "ModuleInterfaces.hpp"
#include "SocketManager.hpp"
#include "CGISocket.hpp"
#include "ClientSocket.hpp"
#include "ServerConfig.hpp"
#include <fcntl.h>
#include <netdb.h>
#include <iostream>
#include <cerrno>
#include <cstring>

namespace
{
}

namespace webserv
{
    CGISocket::CGISocket(ServerConfig& config, CgiJob info, ClientSocket* client)
        : ASocket(CGI_SOCKET, config)
        , _pid(info.pid)
        , _pidValid(1)
        , _client(client)

    {
        _socketFd = info.socketFd;
        _event.events = EPOLLIN;

        int flags;
        
        if ((flags = fcntl(_socketFd, F_GETFL, 0)) == -1)
            throw std::runtime_error("CGISocket construct fcntl get: " + std::string(strerror(errno)));
        if (fcntl(_socketFd, F_SETFL, flags | O_NONBLOCK | FD_CLOEXEC) == -1)
            throw std::runtime_error("CGISocket construct fcntl: " + std::string(strerror(errno)));
    }
    CGISocket::~CGISocket()
    {
        if (_pidValid) kill(_pid, SIGKILL);
    }
    void CGISocket::handleEvent(SocketManager &manager, uint32_t events)
    {
        try
        {
            if (events & EPOLLERR)
            {
                _client->handler.onCgiFailure(CGI_CANCELLED);
                finish(manager);
            }
            else if (events & EPOLLIN)
                readOut(manager);
            else if (events & EPOLLHUP)
            {
                _client->handler.onCgiFailure(CGI_CANCELLED);
                finish(manager);
            }
        }
        catch (const std::exception& e)
        {
            std::cerr << "CGISocket Event Error: " << e.what() << std::endl; //just warns
        }
    }

    void CGISocket::readOut(SocketManager &manager)
    {
        static char buf[4096];
        int len;

        if ((len = recv(_socketFd, buf, 4096, 0)) == -1)
        {
            _client->handler.onCgiFailure(CGI_IO_ERROR);
            finish(manager);
        }
        if (len == 0)
        {
            _client->handler.onCgiOutputEof();
            finish(manager);
        }
        else
            _client->handler.onCgiOutput(buf, len);
    }

    void CGISocket::finish(SocketManager &manager)
    {
        manager.addToDestroy(this);
        _client->handler_result = _client->handler.pollResult();
        _client-> processHandler(manager);
    }

    int CGISocket::getPid() {return _pid;}
    void CGISocket::onExit(int waitStatus)
    {
        _pidValid = 0;
        _client->handler.onCgiExit(waitStatus);
    }

    std::ostream & CGISocket::print(std::ostream & o) const
    {
        return o
            << "CGISocket:" << std::endl
            << " _type: " << _type << std::endl
            << "_socketFd: " << _socketFd << std::endl;
    }
}
