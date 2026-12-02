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
        int     verifyResource(const std::string& path, struct stat& info);
        int     serveFile(ResourceData& data, const ResolvedRoute& route);
        int     serveDirectory(ResourceData& data, const ResolvedRoute& route);
        std::string encodeUrlSegment(const std::string& name);
        std::string encodePath(const std::string& path);
        std::string scapeHtml(const std::string& name);
        std::string getContentType(const std::string& path);
        std::string mountHtml(std::string list);
        std::string convertToLower(const std::string& str);
        std::string trim(const std::string& value);
        bool    verifyContentType(const HttpRequest& request);
        bool    verifyFileName(const ResolvedRoute& route, std::string& fileName);
        bool    mountPath( const ResolvedRoute& route, const std::string& fileName,
                    std::string& path);
        bool    writeData(int fd, const HttpRequest& request);

        int handleGet(ResourceData& data, const ResolvedRoute& route);
        int handlePost(ResourceData& data, const ResolvedRoute& route, const HttpRequest& request);
        int handleDelete(ResourceData& data, const ResolvedRoute& route);

    public:
        FileHandler();
        ~FileHandler();

        int selectMethod(ResourceData& data, const ResolvedRoute& route,
            const HttpRequest& request);
    };
    
}

#endif