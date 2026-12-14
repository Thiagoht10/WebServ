#ifndef CGISOCKET_HPP
# define CGISOCKET_HPP

#include "ASocket.hpp"
#include <iostream>

namespace webserv
{
    enum CGIState
    {
        CGI_WRITING_REQUEST,
        CGI_READING_RESPONSE,
        CGI_CLOSING
    };
    class CGISocket : public ASocket
    {
    private:
        ClientSocket*   _client;
        CGIState        _state;
        int             _pid;
        bool            _pidValid;
        std::string     _body;

        CGISocket(const CGISocket &); //not to implement
        CGISocket & operator=(const CGISocket &); //not to implement
    
    public:
        CGISocket(ServerConfig& config, ClientSocket* client, CgiJob info, std::string body);
        ~CGISocket();

        void handleEvent(SocketManager &manager, uint32_t events);
        void writeRequest(SocketManager &manager);
        void readResponse(SocketManager &manager);

        void    finish(SocketManager &manager, bool fail, CgiFailure failReason);
    
        int     getPid();
        void    onExit(SocketManager &manager, int waitStatus);

        std::ostream & print(std::ostream & o) const;
    };
}

#endif
