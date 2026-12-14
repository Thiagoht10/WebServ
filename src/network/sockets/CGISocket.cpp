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
    CGISocket::CGISocket(ServerConfig& config, ClientSocket* client, CgiJob info, std::string body)
        : ASocket(CGI_SOCKET, config)
        , _client(client)
        , _pid(info.pid)
        , _pidValid(true)
        ,_body(body)
    {
        _socketFd = info.socketFd;
        _event.events = EPOLLOUT;
        _state = CGI_WRITING_REQUEST;
        if (_body.empty())
        {
            _event.events = EPOLLIN;
            _state = CGI_READING_RESPONSE;
        }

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
                finish(manager, true, CGI_CANCELLED);
            else if (events & EPOLLOUT)
                writeRequest(manager);
            else if (events & EPOLLIN)
                readResponse(manager);
            else if (events & EPOLLHUP)
                finish(manager, true, CGI_CANCELLED);
        }
        catch (const std::exception& e)
        {
            std::cerr << "CGISocket Event Error: " << e.what() << std::endl; //just warns
        }
    }

    void CGISocket::writeRequest(SocketManager &manager)
    {
        int len;
        if ((len = send(_socketFd, _body.c_str(), _body.size(), 0)) == -1)
            finish(manager, true, CGI_IO_ERROR);
        _body.erase(0, len);
        if (_body.empty())
        {
            shutdown(_socketFd, SHUT_WR);
            _event.events = EPOLLIN;
            _state = CGI_READING_RESPONSE;
            if (manager.modSocket(_socketFd, &_event) == -1)
                finish(manager, true, CGI_CANCELLED);
        }
    }
    void CGISocket::readResponse(SocketManager &manager)
    {
        static char buf[4096];
        int len;

        if ((len = recv(_socketFd, buf, 4096, 0)) == -1)
            finish(manager, true, CGI_IO_ERROR);
        if (len == 0)
        {
            _client->handler.onCgiOutputEof();
            _client->handler_result = _client->handler.pollResult();
            if (_client->handler_result.state != HANDLER_CGI_PENDING)
                finish(manager, false, CGI_TIMEOUT);
        }
        else
            _client->handler.onCgiOutput(buf, len);
    }

    void CGISocket::finish(SocketManager &manager, bool fail, CgiFailure failReason)
    {
        _state = CGI_CLOSING;
        if (fail)
            _client->handler.onCgiFailure(failReason);
        manager.addToDestroy(this);
        _client->handler_result = _client->handler.pollResult();
        _client->processHandler(manager);
    }

    int CGISocket::getPid() {return _pid;}
    void CGISocket::onExit(SocketManager &manager, int waitStatus)
    {
        _pidValid = false;
        _client->handler.onCgiExit(waitStatus);
        _client->handler_result = _client->handler.pollResult();
        if (_client->handler_result.state != HANDLER_CGI_PENDING)
            finish(manager, false, CGI_TIMEOUT);
    }

    std::ostream & CGISocket::print(std::ostream & o) const
    {
        return o
            << "CGISocket:" << std::endl
            << " _type: " << _type << std::endl
            << "_socketFd: " << _socketFd << std::endl;
    }
}
