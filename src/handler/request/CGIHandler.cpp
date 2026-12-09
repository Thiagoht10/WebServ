#include "ModuleInterfaces.hpp"
#include "RouteResolver.hpp"
#include "CGIPreparation.hpp"
#include <sys/socket.h>
#include <fcntl.h>
#include <unistd.h>

namespace webserv
{
    namespace
    {
        void    executeChild(PreparationData& data, int* sockets)
        {
            close(sockets[0]);

            if (dup2(sockets[1], STDIN_FILENO) == -1
                || dup2(sockets[1], STDOUT_FILENO) == -1)
            {
                close(sockets[1]);
                _exit(1);
            }

            if (sockets[1] != STDIN_FILENO
                    && sockets[1] != STDOUT_FILENO)
                close(sockets[1]);

            if (chdir(data.scriptPath.c_str()) == -1)
                _exit(1);

            execve(data.interpreter.c_str(), &data.argv[0], &data.envp[0]);
            _exit(1);
        }
    }
    struct CGIHandler::Impl
    {
        std::string interpreter;
        std::string script;
        std::vector<std::string> envp;
    };
    
    CGIHandler::CGIHandler()
        : _impl(new Impl())
    {}

    CGIHandler::~CGIHandler()
    {
        delete _impl;
    }

    HandlerResult CGIHandler::start(const HttpRequest& request, const ResolvedRoute& route)
    {
        HandlerResult result;
        PreparationData data;
        CGIPreparation preparation;

        preparation.preparation(request, route, data);
        if (data.statusCode != 0)
        {
            result.state = HANDLER_ERROR;
            result.response.statusCode = data.statusCode;
            result.response.closeConnection = true;
            result.response.body.clear();
            result.response.headers.clear();
            result.detail = "Failed to prepare CGI";
        
            return result;
        }

        int sockets[2];

        if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == -1)
        {
            result.state = HANDLER_ERROR;
            result.response.statusCode = 500;
            result.response.closeConnection = true;
            result.detail = "Failed to create CGI socketpair";
                
            return result;
        }

        int flags = fcntl(sockets[0], F_GETFL);

        if (flags == -1 || fcntl(sockets[0], F_SETFL, flags | O_NONBLOCK) == -1)
        {
            close(sockets[0]);
            close(sockets[1]);

            result.state = HANDLER_ERROR;
            result.response.statusCode = 500;
            result.response.closeConnection = true;
            result.detail = "Failed to configure CGI socket";
            
            return result;
        }

        pid_t pid = fork();

        if (pid == -1)
        {
            close(sockets[0]);
            close(sockets[1]);

            result.state = HANDLER_ERROR;
            result.response.statusCode = 500;
            result.response.closeConnection = true;
            result.detail = "Failed to fork CGI";
        
            return result;
        }

        if (pid == 0)
            executeChild(data, sockets);

        close(sockets[1]);

        result.state = HANDLER_CGI_PENDING;
        result.cgi.pid = pid;
        result.cgi.socketFd = sockets[0];

        return result;
    }
}
