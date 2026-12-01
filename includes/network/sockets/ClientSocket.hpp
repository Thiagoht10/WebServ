#ifndef CLIENTSOCKET_HPP
# define CLIENTSOCKET_HPP

#include "ModuleInterfaces.hpp"
#include "ASocket.hpp"
#include <iostream>
#include <sys/types.h>
#include <sys/socket.h>

namespace webserv
{
    // enum ClientState
    // {
    //     CLIENT_READING_REQUEST,
    //     CLIENT_PROCESSING_REQUEST,
    //     CLIENT_WAITING_CGI,
    //     CLIENT_WRITING_RESPONSE
    // };

    class ClientSocket : public ASocket
    {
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

        HttpResponseBuilder builder; //class
        SerializedResponse  response;

        ClientSocket(const ServerConfig& config, int socketFd);
        ~ClientSocket();

        void handleEvent(Webserv &data, uint32_t events);
        void readRequest(Webserv &data);
        void processRequest(Webserv &data);
        void writeResponse(Webserv &data);

        void changeState(Webserv &data, ClientState state);
        void throwSocketError(Webserv &data, std::string msg);
        void implode(Webserv &data);
    
    private:
        ClientSocket(const ClientSocket &);
        ClientSocket & operator=(const ClientSocket &);
    };
    std::ostream & operator<<(std::ostream & o, const ClientSocket & i);
}

#endif
