#ifndef CLIENTSOCKET_HPP
# define CLIENTSOCKET_HPP

#include "ModuleInterfaces.hpp"
#include "ASocket.hpp"
#include <iostream>
#include <sys/types.h>
#include <sys/socket.h>

namespace webserv
{
    class CGISocket;
    enum ClientState
    {
        CLIENT_READING_REQUEST,
        CLIENT_PROCESSING_REQUEST,
        CLIENT_WAITING_CGI,
        CLIENT_WRITING_RESPONSE,
        CLIENT_CLOSING
    };

    class ClientSocket : public ASocket
    {
    private:
        ClientSocket(const ClientSocket &); //not to implement
        ClientSocket & operator=(const ClientSocket &); //not to implement

    public:
        ClientState state;
        bool        epollrdhup;
    
        struct sockaddr_storage their_addr;
        socklen_t               addr_size;

        std::string         unreadBytes;
        HttpParser          parser; //class
        ParseResult         result;
        HttpRequest         request;

        RequestHandler      handler; //class
        HandlerResult       handler_result;
        ResponseData        response_data;
        CGISocket*          cgi;

        HttpResponseBuilder builder; //class
        SerializedResponse  response;

        ClientSocket(ServerConfig& config, int listeningSocketFd);
        ~ClientSocket();

        void handleEvent(SocketManager &manager, uint32_t events);
        void readRequest(SocketManager &manager);
        void processRequest(SocketManager &manager);
        void processHandler(SocketManager &manager);
        void writeResponse(SocketManager &manager);

        void changeState(SocketManager &manager, ClientState state);
        void throwSocketError(SocketManager &manager, std::string msg);
        void makeError(SocketManager &manager, int statusCode);
        void finish(SocketManager &manager);

        std::ostream & print(std::ostream & o) const;
    };
}

#endif
