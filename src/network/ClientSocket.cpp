#include "Webserv.hpp"
#include "ClientSocket.hpp"
#include "ServerConfig.hpp"
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <cstring>
#include <exception>
#include <iostream>

namespace
{
}

namespace webserv
{
    ClientSocket::ClientSocket(const ServerConfig& config, int socketFd)
        : ASocket(config, CLIENT_SOCKET, socketFd)
        , parser(_config->maxBodyBytes)
    {
        _event.events = EPOLLIN | EPOLLRDHUP;
        state = ClientState::CLIENT_READING_REQUEST;
    }
    ClientSocket::~ClientSocket() {}
    void ClientSocket::handleEvent(Webserv &data, uint32_t events)
    {
        if (events & (EPOLLERR | EPOLLHUP))
            implode(data);
        else if (events & EPOLLRDHUP)
            ;// ????
        else if (events & EPOLLIN)
            readRequest(data);
        else if (events & EPOLLOUT)
            writeResponse(data);
    }

    void ClientSocket::readRequest(Webserv &data)
    {
        static char buf[1000];
        int len;

        if ((len = recv(_socketFd, buf, 1000, 0)) == -1)
            ;//???
        unreadBytes.append(buf, len);
        if (len == 0)
            result = parser.endOfInput();
        else
            result = parser.feed(unreadBytes.c_str(), unreadBytes.size());
        unreadBytes.erase(0, result.consumed);
        if (result.state == !ParseState::PARSE_NEED_MORE)
            processRequest(data);
    }
    void ClientSocket::processRequest(Webserv &data)
    {
        changeState(data, CLIENT_PROCESSING_REQUEST);
        if (result.state == ParseState::PARSE_COMPLETE)
        {
            request = parser.request();
            parser.reset();
            handler_result = handler.handle(request, *_config);
            if (handler_result.state == HandlerState::HANDLER_CGI_PENDING)
            {
                
            }
            else
            {
                if (handler_result.state == HandlerState::HANDLER_READY)
                    response = builder.build(request, handler_result.response);
                else if (handler_result.state == HandlerState::HANDLER_ERROR)
                    response = builder.buildError(handler_result.response);
                changeState(data, CLIENT_WRITING_RESPONSE);
            }
        }
        else if (result.state == ParseState::PARSE_ERROR)
        {
        }
    }
    void ClientSocket::writeResponse(Webserv &data)
    {
        int len;
        if ((len = send(_socketFd, response.bytes.c_str(), response.bytes.size(), 0)) == -1)
            ;//???
        response.bytes.erase(0, len);
        if (response.bytes.empty())
        {
            if (response.closeAfterSend)
                implode(data);
            else
                changeState(data, CLIENT_READING_REQUEST);
        }
    }

    void ClientSocket::changeState(Webserv &data, ClientState tempState)
    {
        state = tempState;
        if (state == ClientState::CLIENT_READING_REQUEST)
            _event.events = EPOLLIN | EPOLLRDHUP;
        else if (state == ClientState::CLIENT_PROCESSING_REQUEST
            || state == ClientState::CLIENT_WAITING_CGI)
            _event.events = EPOLLRDHUP;
        if (state == ClientState::CLIENT_WRITING_RESPONSE)
            _event.events = EPOLLOUT | EPOLLRDHUP;
        if(epoll_ctl(data.epollfd, EPOLL_CTL_MOD, _socketFd, &_event) == -1)
            ;//throw std::runtime_error("epoll_ctl: " + std::string(strerror(errno)));
    }
    void ClientSocket::implode(Webserv &data)
    {
        data.rmSocket(this);
        delete this;
        // throw or cerr or nothing? // in case of extra var?
    }
}
