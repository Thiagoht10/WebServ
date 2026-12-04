#include "ASocket.hpp"
#include "ListeningSocket.hpp"
#include "SocketManager.hpp"
#include "ServerConfig.hpp"
#include "helpersAuto.hpp"
#include <exception>
#include <cstring>
#include <unistd.h>
#include <sys/epoll.h>
#include <cerrno>

namespace
{
}

namespace webserv
{
    SocketManager::SocketManager()
    {
        if ((_epollfd = epoll_create1(0)) == -1)
            throw std::runtime_error("Unnable to create epoll: " + std::string(strerror(errno)));
    }
    SocketManager::~SocketManager()
    {
        std::set<ASocket*>::const_iterator it;
        for (it = _sockets.begin(); it != _sockets.end(); ++it)
            delete *it;
        close(_epollfd);
    }

    void SocketManager::addSocket(ASocket* socket)
    {
        if(epoll_ctl(_epollfd, EPOLL_CTL_ADD, socket->getFd(), &socket->getEventRef()) == -1)
            throw std::runtime_error("epoll_ctl add: " + std::string(strerror(errno)));
        try
            {_sockets.insert(socket);}
        catch (const std::exception& e)
        {
            rmSocket(socket);
            throw std::runtime_error("_sockets insert: " + std::string(e.what()));
        }
    }
    void SocketManager::rmSocket(ASocket* socket)
    {
        epoll_ctl(_epollfd, EPOLL_CTL_DEL, socket->getFd(), NULL);
        _sockets.erase(socket);
    }
    int SocketManager::modSocket(int fd, epoll_event *event)
        {return (epoll_ctl(_epollfd, EPOLL_CTL_MOD, fd, event));}
    bool SocketManager::empty() {return (_sockets.empty());}
    void SocketManager::addToDestroy(ASocket* socket)
    {
        try
            {_toDestroy.insert(socket);}
        catch (const std::exception& e)
            {throw std::runtime_error("_toDestroy insert: " + std::string(e.what()));}
    }
    void SocketManager::flush()
    {        
        std::set<ASocket*>::const_iterator it;
        for (it = _toDestroy.begin(); it != _toDestroy.end(); ++it)
        {
            rmSocket(*it);
            delete *it;
        }
        _toDestroy.clear();
    }

    void SocketManager::create_lis_sockets(std::vector<ServerConfig> &serversConfigs)
    {
        std::vector<ServerConfig>::iterator it;
        for (it = serversConfigs.begin(); it != serversConfigs.end(); ++it)
        {
            std::vector<ListenAddress>::iterator it2;
            for (it2 = it->listeners.begin(); it2 != it->listeners.end(); ++it2)
            {
                try
                {
                    AutoSocketPtr socket(new ListeningSocket(*it, *it2));
                    addSocket(static_cast<ASocket*>(socket.ptr));
                    socket.release();
                }
                catch (const std::exception& e)
                {
                    throw std::runtime_error("create_lis_sockets: " + std::string(e.what()));
                }
            }
        }
    }

    void SocketManager::handleEvents()
    {
        static struct epoll_event   events[10];
        webserv::ASocket*           socket;
        int                         n;

        if ((n = epoll_wait(_epollfd, events, 10, -1)) == -1)
        {
            if (errno != EINTR)
                throw std::runtime_error("Epoll_wait error: " + std::string(strerror(errno)));
            std::cerr << "Epoll_wait Interrupted" << std::endl;
            return ;
        }
        for (int i = 0; i < n; i++)
        {
            socket = static_cast<webserv::ASocket*>(events[i].data.ptr);
            socket->handleEvent(*this, events[i].events);
        }
    }

    std::ostream & SocketManager::print(std::ostream & o) const
    {
        o << "----------------------------------------------" << std::endl;
        o << "SocketManager:" << std::endl;
        o << "epollfd: " << _epollfd << std::endl;

        o << "sockets:" << std::endl;
        std::set<ASocket*>::const_iterator it;
        for (it = _sockets.begin(); it != _sockets.end(); ++it)
            o << **it << std::endl;
        o << std::endl;
        o << "----------------------------------------------" << std::endl;

        return o;
    }
    std::ostream & operator<<(std::ostream & o, const SocketManager & i)
        {return i.print(o);}
}
