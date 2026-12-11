#include "SocketManager.hpp"
#include "ClientSocket.hpp"
#include "CGISocket.hpp"
#include "ServerConfig.hpp"
#include "helpersAuto.hpp"
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <cstring>
#include <exception>
#include <iostream>
#include <cerrno>

namespace
{
}

namespace webserv
{
    ClientSocket::ClientSocket(ServerConfig& config, int listeningSocketFd)
        : ASocket(CLIENT_SOCKET, config)
        , state(CLIENT_READING_REQUEST)
        , epollrdhup(0)
        , addr_size(sizeof(their_addr))
        , parser(_config->maxBodyBytes)
        , cgi(0)
    {
        AutoFd sockfd;
        int flags;

        if ((sockfd.fd = accept(listeningSocketFd, (struct sockaddr *)&their_addr, &addr_size)) == -1)
            throw std::runtime_error("ClientSocket construct accept: " + std::string(strerror(errno)));
        if ((flags = fcntl(sockfd.fd, F_GETFL, 0)) == -1)
            throw std::runtime_error("ClientSocket construct fcntl get: " + std::string(strerror(errno)));
        if (fcntl(sockfd.fd, F_SETFL, flags | O_NONBLOCK | FD_CLOEXEC) == -1)
            throw std::runtime_error("ClientSocket construct fcntl: " + std::string(strerror(errno)));
        
        _socketFd = sockfd.release();
        _event.events = EPOLLIN | EPOLLRDHUP;
    }
    ClientSocket::~ClientSocket() {}
    void ClientSocket::handleEvent(SocketManager &manager, uint32_t events)
    {
        try
        {
            if (events & (EPOLLERR | EPOLLHUP))
                finish(manager);
            else if (events & EPOLLRDHUP)
                {epollrdhup = 1; changeState(manager, state);}
            else if (events & EPOLLIN)
                readRequest(manager);
            else if (events & EPOLLOUT)
                writeResponse(manager);
        }
        catch (const std::exception& e)
        {
            std::cerr << "ClientSocket Event Error: " << e.what() << std::endl; //just warns
        }
    }

    void ClientSocket::readRequest(SocketManager &manager)
    {
        static char buf[4096];
        int len;

        if ((len = recv(_socketFd, buf, 4096, 0)) == -1)
            throwSocketError(manager, "recv: " + std::string(strerror(errno)));
        unreadBytes.append(buf, len);
        if (len == 0)
            result = parser.endOfInput();
        else
            result = parser.feed(unreadBytes.c_str(), unreadBytes.size());
        unreadBytes.erase(0, result.consumed);
        if (result.state != PARSE_NEED_MORE)
            processRequest(manager);
    }
    void ClientSocket::processRequest(SocketManager &manager)
    {
        changeState(manager, CLIENT_PROCESSING_REQUEST);
        if (result.state == PARSE_COMPLETE)
        {
            request = parser.request();
            parser.reset();
            handler_result = handler.handle(request, *_config);
            processHandler(manager);
        }
        else if (result.state == PARSE_ERROR)
        {
            response_data = handler.makeError(result.httpStatus, *_config);
            response = builder.buildError(response_data);
            changeState(manager, CLIENT_WRITING_RESPONSE);
        }
    }
    void ClientSocket::processHandler(SocketManager &manager)
    {
        if (handler_result.state == HANDLER_CGI_PENDING)
        {
            AutoFd tempFd(handler_result.cgi.socketFd);
            AutoPid tempPid(handler_result.cgi.pid);
            AutoSocketPtr socket(new CGISocket(*_config, handler_result.cgi, this));
            tempFd.release();
            tempPid.release();
            manager.addSocket(socket.ptr);
            cgi = dynamic_cast<CGISocket*>(socket.ptr);
            socket.release();
        }
        else
        {
            if (handler_result.state == HANDLER_READY)
                response = builder.build(request, handler_result.response);
            else if (handler_result.state == HANDLER_ERROR)
                response = builder.buildError(handler_result.response);
            changeState(manager, CLIENT_WRITING_RESPONSE);
        }
    }
    void ClientSocket::writeResponse(SocketManager &manager)
    {
        int len;
        if ((len = send(_socketFd, response.bytes.c_str(), response.bytes.size(), 0)) == -1)
            throwSocketError(manager, "send: " + std::string(strerror(errno)));
        response.bytes.erase(0, len);
        if (response.bytes.empty())
        {
            if (response.closeAfterSend || epollrdhup)
                finish(manager);
            else
                changeState(manager, CLIENT_READING_REQUEST);
        }
    }

    void ClientSocket::changeState(SocketManager &manager, ClientState tempState)
    {
        uint32_t events(0);
        state = tempState;
        if (state == CLIENT_READING_REQUEST)
            events = EPOLLIN;
        else if (state == CLIENT_PROCESSING_REQUEST
            || state == CLIENT_WAITING_CGI)
            events = 0;
        else if (state == CLIENT_WRITING_RESPONSE)
            events = EPOLLOUT;
        if (!epollrdhup)
            events |= EPOLLRDHUP;
        if(events != _event.events)
        {
            _event.events = events;
            if (manager.modSocket(_socketFd, &_event) == -1)
                throwSocketError(manager, "modSocket: " + std::string(strerror(errno)));
        }
    }
    void ClientSocket::throwSocketError(SocketManager &manager, std::string msg)
    {
        if (state == CLIENT_READING_REQUEST
            || state == CLIENT_WRITING_RESPONSE)
        {
            finish(manager);
        }
        else if (state == CLIENT_PROCESSING_REQUEST
            || state == CLIENT_WAITING_CGI)
        {
            if (cgi)
            {
                handler.onCgiFailure(CGI_CANCELLED);
                cgi->finish(manager);
            }
            else
            {
                response_data = handler.makeError(500, *_config);
                response = builder.buildError(response_data);
                changeState(manager, CLIENT_WRITING_RESPONSE);
            }
        }
        throw std::runtime_error(msg);
    }
    void ClientSocket::finish(SocketManager &manager)
    {
        manager.addToDestroy(this);
        if (cgi)
            manager.addToDestroy(cgi);
    }

    std::ostream & ClientSocket::print(std::ostream & o) const
    {
        return o
            << "ClientSocket:" << std::endl
            << " _type: " << _type << std::endl
            << "_socketFd: " << _socketFd << std::endl

            << std::endl
            << "state: " << state << std::endl
            << "epollrdhup: " << epollrdhup << std::endl

            << std::endl
            << "unreadBytes: " << unreadBytes << std::endl
            << "result.state: " << result.state << std::endl
            << "result.consumed: " << result.consumed << std::endl
            << "result.httpStatus: " << result.httpStatus << std::endl
            << "result.detail: " << result.detail << std::endl
            << "request.method: " << request.method << std::endl
            << "request.target: " << request.target << std::endl
            << "request.version: " << request.version << std::endl
            // falta vector headers
            << "request.body: " << request.body << std::endl
            << "request.keepAlive: " << request.keepAlive << std::endl

            //falta handler

            << std::endl
            << "response.bytes: " << response.bytes << std::endl
            << "response.closeAfterSend: " << response.closeAfterSend << std::endl
        ;
    }
}
