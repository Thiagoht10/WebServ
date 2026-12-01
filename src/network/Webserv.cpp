#include "Webserv.hpp"
#include "ServerConfig.hpp"
#include <exception>
#include <cstring>
#include <unistd.h>
#include <sys/epoll.h>

namespace
{
}

namespace webserv
{
    Webserv::Webserv(const char *config_file) : epollfd(-1)
    {
        try
        {
            ConfigLoader loader;
            servers = loader.load(config_file);

            if ((epollfd = epoll_create1(0)) == -1)
                throw std::runtime_error("Unnable to create epoll: " + std::string(strerror(errno)));
            
            create_lis_sockets(*this);
        }
        catch (const std::exception& e)
        {
            cleanup();
            throw std::runtime_error("Configuration error: " + std::string(e.what()));
        }
    }
    Webserv::~Webserv() {cleanup();}
    void Webserv::cleanup()
    {
        // std::vector<webserv::ServerConfig>::const_iterator it;
        // for (it = servers.begin(); it != servers.end(); ++it)
        //     ///...

        std::set<ASocket*>::const_iterator it2;
        for (it2 = sockets.begin(); it2 != sockets.end(); ++it2)
            delete *it2;

        close(epollfd);
    }
    void Webserv::addSocket(ASocket* socket)
    {
        if(epoll_ctl(epollfd, EPOLL_CTL_ADD, socket->getFd(), &socket->getEvent()) == -1)
            throw std::runtime_error("epoll_ctl: " + std::string(strerror(errno)));
        sockets.insert(socket);
    }
    void Webserv::rmSocket(ASocket* socket)
    {
        epoll_ctl(epollfd, EPOLL_CTL_DEL, socket->getFd(), NULL);
        sockets.erase(socket);
    }
    std::ostream & operator<<(std::ostream & o, const Webserv & i)
    {
        o << "----------------------------------------------" << std::endl;
        o << "Webserv:" << std::endl;

        // o << "servers:" << std::endl;
        // std::vector<webserv::ServerConfig>::const_iterator it;
        // for (it = i.servers.begin(); it != i.servers.end(); ++it)
        //     o << *it << std::endl;
        // o << std::endl;

        o << "sockets:" << std::endl;
        std::set<ASocket*>::const_iterator it2;
        for (it2 = i.sockets.begin(); it2 != i.sockets.end(); ++it2)
            o << **it2 << std::endl;
        o << std::endl;

        o << "epollfd: " << i.epollfd << std::endl;
        o << "----------------------------------------------" << std::endl;

        return o;
    }
}
