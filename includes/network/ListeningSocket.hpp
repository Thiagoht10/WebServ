#ifndef LISTENINGSOCKET_HPP
# define LISTENINGSOCKET_HPP

#include "ASocket.hpp"
#include <iostream>
#include <set>

namespace webserv
{
    class ListeningSocket : public ASocket
    {
    public:
        ListeningSocket(const ServerConfig& config, int socketFd);
        ~ListeningSocket();

        void handleEvent(Webserv &data, uint32_t events);
    
    private:
        ListeningSocket(const ListeningSocket &);
        ListeningSocket & operator=(const ListeningSocket &);
    };
    std::ostream & operator<<(std::ostream & o, const ListeningSocket & i);

    void create_lis_sockets(Webserv &data);
}

#endif
