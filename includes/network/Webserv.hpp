#ifndef WEBSERV_HPP
# define WEBSERV_HPP

#include "ServerConfig.hpp"
#include "ASocket.hpp"
#include "CGISocket.hpp"
#include "ClientSocket.hpp"
#include "ListeningSocket.hpp"
#include "helpersAuto.hpp"
#include <vector>
#include <set>
#include <iostream>

namespace webserv
{
    class Webserv
    {
    public:
        std::vector<ServerConfig>   servers;
        std::set<ASocket*>          sockets;
        int                         epollfd;

        Webserv(const char *config_file);
        ~Webserv();

        void cleanup();
        void addSocket(ASocket* socket);
        void rmSocket(ASocket* socket);
    
    private:
        Webserv(const Webserv &);
        Webserv & operator=(const Webserv &);
    };
    std::ostream & operator<<(std::ostream & o, const Webserv & i);
}

#endif
