#ifndef FILE_HANDLER_HPP
#define FILE_HANDLER_HPP

#include "RouteResolver.hpp"
#include <sys/stat.h>
#include <string>

namespace webserv
{
    struct ResourceData
    {
        int statusCode;
        std::string body;
        std::string contentType;
        bool closeConection;

        ResourceData() 
            : statusCode(200), closeConection(false) {}
    };
    
    class FileHandler
    {
    private:
        struct  Impl;
        Impl*   _impl;

        int     verifyResource(const std::string& path, struct stat& info);
        int     serveFile(ResourceData& data, const ResolvedRoute& route);
        int     serveDirectory(ResourceData& data, const ResolvedRoute& route);
        std::string encodeUrlSegment(const std::string& name);
        std::string encodePath(const std::string& path);
        std::string scapeHtml(const std::string& name);
        std::string getContentType(const std::string& path);
        std::string mountHtml(std::string list);

        int handleGet(ResourceData& data, const ResolvedRoute& route);

    public:
        FileHandler();
        ~FileHandler();

        int selectMethod(ResourceData& data, const ResolvedRoute& route,
            const HttpRequest& request);
    };
    
}

#endif