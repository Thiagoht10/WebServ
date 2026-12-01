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
        , epollrdhup(0)
        , parser(_config->maxBodyBytes)
    {
        _event.events = EPOLLIN | EPOLLRDHUP;
        state = ClientState::CLIENT_READING_REQUEST;
    }
    ClientSocket::~ClientSocket() {}
    void ClientSocket::handleEvent(Webserv &data, uint32_t events)
    {
        try
        {
            if (events & (EPOLLERR | EPOLLHUP))
                implode(data);
            else if (events & EPOLLRDHUP)
                {epollrdhup = 1; changeState(data, state);}
            else if (events & EPOLLIN)
                readRequest(data);
            else if (events & EPOLLOUT)
                writeResponse(data);
        }
        catch (const std::exception& e)
        {
            std::cerr << "Event Error: " << e.what() << std::endl; //just warns
        }
    }

    void ClientSocket::readRequest(Webserv &data)
    {
        static char buf[4096];
        int len;

        if ((len = recv(_socketFd, buf, 4096, 0)) == -1)
            throwSocketError(data, "recv: " + std::string(strerror(errno)));
        unreadBytes.append(buf, len);
        if (len == 0)
            result = parser.endOfInput();
        else
            result = parser.feed(unreadBytes.c_str(), unreadBytes.size());
        unreadBytes.erase(0, result.consumed);
        if (result.state != ParseState::PARSE_NEED_MORE)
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
                // implement cgi here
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
            response_data = handler.makeError(result.httpStatus, *_config);
            response = builder.buildError(response_data);
            changeState(data, CLIENT_WRITING_RESPONSE);
        }
    }
    void ClientSocket::writeResponse(Webserv &data)
    {
        int len;
        if ((len = send(_socketFd, response.bytes.c_str(), response.bytes.size(), 0)) == -1)
            throwSocketError(data, "send: " + std::string(strerror(errno)));
        response.bytes.erase(0, len);
        if (response.bytes.empty())
        {
            if (response.closeAfterSend || epollrdhup)
                implode(data);
            else
                changeState(data, CLIENT_READING_REQUEST);
        }
    }

    void ClientSocket::changeState(Webserv &data, ClientState tempState)
    {
        state = tempState;
        if (state == ClientState::CLIENT_READING_REQUEST)
            _event.events = EPOLLIN;
        else if (state == ClientState::CLIENT_PROCESSING_REQUEST
            || state == ClientState::CLIENT_WAITING_CGI)
            _event.events = 0;
        else if (state == ClientState::CLIENT_WRITING_RESPONSE)
            _event.events = EPOLLOUT;
        if (!epollrdhup)
            _event.events |= EPOLLRDHUP;
        if(state != ClientState::CLIENT_PROCESSING_REQUEST
            && epoll_ctl(data.epollfd, EPOLL_CTL_MOD, _socketFd, &_event) == -1)
            throwSocketError(data, "epoll_ctl: " + std::string(strerror(errno)));
    }
    void ClientSocket::throwSocketError(Webserv &data, std::string msg)
    {
        if (state == ClientState::CLIENT_READING_REQUEST
            || state == ClientState::CLIENT_WRITING_RESPONSE)
        {
            implode(data);
        }
        else if (state == ClientState::CLIENT_PROCESSING_REQUEST
            || state == ClientState::CLIENT_WAITING_CGI)
        {
            // implement cancel cgi here
            response_data = handler.makeError(500, *_config);
            response = builder.buildError(response_data);
            changeState(data, CLIENT_WRITING_RESPONSE);
        }
        throw std::runtime_error(msg);
    }
    void ClientSocket::implode(Webserv &data)
    {
        data.rmSocket(this);
        delete this;
    }
}
