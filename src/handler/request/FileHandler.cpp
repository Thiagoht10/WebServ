#include "FileHandler.hpp"
#include <cerrno>
#include <cctype>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <sstream>
#include <cstdio>

namespace webserv
{
    FileHandler::FileHandler()
    {}

    FileHandler::~FileHandler()
    {}

    int    FileHandler::verifyResource(const std::string& path, struct stat& info)
    {
        int status;

        status = stat(path.c_str(), &info);

        if (status != 0)
        {
            if (errno == ENOENT || errno == ENOTDIR)
                return 404;
            if (errno == EACCES)
                return 403;
            return 500;
        }

        return status;
    }

    int FileHandler::serveFile(ResourceData& data, const ResolvedRoute& route)
    {
        int fd = open(route.phisicalPath.c_str(), O_RDONLY);

        if (fd == -1)
        {
            if (errno == ENOENT || ENOTDIR)
                return 404;
            if (errno == EACCES)
                return 403;
            return 500;
        }

        std::string content;
        char buffer[4096];

        while (true)
        {
            ssize_t bytesRead = read(fd, buffer, sizeof(buffer));
            if (bytesRead > 0)
                content.append(buffer, static_cast<size_t>(bytesRead));
            
            else if (bytesRead == 0)
                break;
            else
            {
                if (errno == EINTR)
                    continue;
                
                close(fd);
                return 500;
            }
        }
        
        close(fd);
        data.body.swap(content);
        data.statusCode = 200;
        data.contentType = getContentType(route.phisicalPath);
        return 0;
    }

    int FileHandler::serveDirectory(ResourceData& data, const ResolvedRoute& route)
    {
        std::string pathFile = route.phisicalPath;

        if (!route.config->indexFile.empty())
        {
            if (!pathFile.empty() && pathFile[pathFile.size() - 1] != '/')
                pathFile += '/';
            
            pathFile += route.config->indexFile;

            ResolvedRoute routeTpm = route;
            routeTpm.phisicalPath = pathFile;

            return serveFile(data, routeTpm);
        }

        else if (route.config->directoryListing)
        {
            DIR* dir = opendir(route.phisicalPath.c_str());
            if (!dir)
            {
                if (errno == ENOENT || errno == ENOTDIR)
                    return 404;
                if (errno == EACCES)
                    return 403;
                return 500;
            }

            std::ostringstream list;
            list << "<ul>";

            while (true)
            {
                errno = 0;
                struct dirent* entry;
                entry = readdir(dir);

                if (!entry)
                {
                    int erro = errno;
                    closedir(dir);

                    if (erro != 0)
                        return 500;
                    
                    break;
                }

                std::string name(entry->d_name);
                if (name == "." || name == "..")
                    continue;
                
                std::string link = encodePath(route.path);

                if (!link.empty() && link[link.size() - 1] != '/')
                    link += '/';

                link += encodeUrlSegment(name);

                list << "<li><a href=\"" << scapeHtml(link) << "\">"
                    << scapeHtml(name) << "</a></li>";
            }

            list << "</ul>";

            data.body = mountHtml(list.str());
            data.statusCode = 200;
        }

        else
            return 403;
            
        return 0;
    }

    std::string FileHandler::encodeUrlSegment(const std::string& name)
    {
        std::string result;
        const char* hex = "0123456789ABCDEF";

        for (size_t i = 0; i < name.size(); i++)
        {
            unsigned char c = static_cast<unsigned char>(name[i]);

            if ((c >= '0' && c <= '9')
                || (c >= 'a' && c <= 'z')
                || (c >= 'A' && c <= 'Z')
                || c == '.' || c == '-' || c == '_' || c == '~')
            {
                result += name[i];
            }

            else
            {
                unsigned char byte = static_cast<unsigned char>(name[i]);

                result += '%';
                result += hex[byte / 16];
                result += hex[byte % 16];
            }
        }
        
        return result;
    }

    std::string FileHandler::encodePath(const std::string& path)
    {
        std::string result;
        std::string segment;
        
        for (size_t i = 0; i < path.size(); i++)
        {
            if (path[i] != '/')
                segment += path[i];
            
            else
            {
                result += encodeUrlSegment(segment);
                result += '/';
                segment.clear();
            }
        }
        
        result += encodeUrlSegment(segment);
        return result;
    }

    std::string FileHandler::scapeHtml(const std::string& name)
    {
        std::string result;

        for (size_t i = 0; i < name.size(); i++)
        {
            if (name[i] == '&')
                result += "&amp;";
            else if (name[i] == '<')
                result += "&lt;";
            else if (name[i] == '>')
                result += "&gt;";
            else if (name[i] == '"')
                result += "&quot;";
            else if (name[i] == '\'')
                result += "&#39;";
            else
                result += name[i];
        }

        return result;
    }

    std::string FileHandler::getContentType(const std::string& path)
    {
        std::string result;
        std::string extension;
        size_t dot;
        size_t slash;

        struct MimeType
        {
            const char* extension;
            const char* contentType;
        };

        const MimeType types[] = {
            {".html", "text/html"},
            {".htm",  "text/html"},
            {".css",  "text/css"},
            {".js",   "text/javascript"},
            {".png",  "image/png"},
            {".jpg",  "image/jpeg"},
            {".jpeg", "image/jpeg"}
        };

        dot = path.find_last_of('.');
        slash = path.find_last_of('/');

        if (dot == path.npos || (slash != path.npos && dot < slash))
            return "application/octet-stream";

        extension = path.substr(dot);

        size_t count = sizeof(types) / sizeof(types[0]);

        for (size_t i = 0; i < count; ++i)
        {
            if (extension == types[i].extension)
                return types[i].contentType;
        }

        return "application/octet-stream";
    }

    std::string FileHandler::mountHtml(std::string list)
    {
        std::ostringstream html;

        html << "<!DOCTYPE html>" 
            << "<html><head><title>" << "listening address" << "</title></head>"
            << "<body>" << list << "</body></html>";

        return html.str();
    }

    int FileHandler::handleGet(ResourceData& data, const ResolvedRoute& route)
    {
        struct stat info;
        int status;

        status = verifyResource(route.phisicalPath, info);
        if (status != 0)
            return status;

        if (S_ISREG(info.st_mode))
            return serveFile(data, route);
        
        if (S_ISDIR(info.st_mode))
            return serveDirectory(data, route);

        return 0;
    }

    std::string FileHandler::convertToLower(const std::string& str)
    {
        std::string result;

        for (size_t i = 0; i < str.size(); i++)
        {
            result += static_cast<char>(std::tolower(static_cast<unsigned char>(str[i])));
        }

        return result;
    }

    std::string    FileHandler::trim(const std::string& value)
    {
        std::string filteredValue;
        size_t  first = value.find_first_not_of(" \t");

        if (first == value.npos)
            return filteredValue;

        size_t  last = value.find_last_not_of(" \t");
        
        filteredValue = value.substr(first, last - first + 1);
        
        return filteredValue;
    }

    bool FileHandler::verifyContentType(const HttpRequest& request)
    {
        for (size_t i = 0; i < request.headers.size(); ++i)
        {
            std::string name = request.headers[i].name;

            if (convertToLower(trim(name)) == "content-type")
            {
                std::string value = request.headers[i].value;

                size_t pos = value.find(';');
                std::string mediaType = convertToLower(trim(value.substr(0, pos)));

                if (mediaType == "application/octet-stream")
                    return true;
            }
        }

        return false;
    }

    bool    FileHandler::verifyFileName(const ResolvedRoute& route, std::string& fileName)
    {
        std::string prefix = route.config->path;
        std::string file = route.path.substr(prefix.size());

        if (!file.empty() && file[0] == '/')
            file = file.substr(1);

        if (file.empty() || file == "." || file == "..")
            return false;

        if (file.find("..") != file.npos)
            return false;

        if (file.find_first_of("/\\\0") != file.npos)
            return false;

        fileName = file;
        return true;
    }

    bool    FileHandler::mountPath(const ResolvedRoute& route, const std::string& fileName,
            std::string& path)
    {
        std::string result = route.config->uploadDirectory;

        if (result.empty())
            return false;

        if (result[result.size() - 1] != '/')
            result += '/';

        result += fileName;

        path = result;
        return true;
    }

    bool FileHandler::writeData(int fd, const HttpRequest& request)
{
    size_t total = request.body.size();
    size_t written = 0;
    size_t attempts = 0;

    while (written < total)
    {
        ssize_t bytes = write(fd, request.body.data() + written, total - written);

        if (bytes < 0 && attempts < 2)
        {
            attempts++;
            continue;
        }

        if (bytes <= 0)
            return false;

        written += static_cast<size_t>(bytes);
        attempts = 0;
    }

    return true;
}

    int FileHandler::handlePost(ResourceData& data, const ResolvedRoute& route,
            const HttpRequest& request)
    {
        std::string fileName;
        std::string path;

        if (!route.config->uploadEnabled)
            return 403;

        if (!verifyContentType(request))
            return 415;
        
        if (!verifyFileName(route, fileName))
            return 400;

        if (!mountPath(route, fileName, path))
            return 400;

        int fd = open(path.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0644);
        if (fd < 0)
            return 409;

        if (!writeData(fd, request))
        {
            close(fd);
            std::remove(path.c_str());
            return 500;
        }
        
        close(fd);

        data.statusCode = 201;
        data.contentType = "text/plain";
        data.body = "file sent.\n";
        data.closeConection = false;
        return 0;
    }

    int FileHandler::handleDelete(ResourceData& data, const ResolvedRoute& route)
    {
        std::string fileName;
        std::string path;
        int status;
        struct stat info;

        if (!verifyFileName(route, fileName))
            return 400;

        if (!mountPath(route, fileName, path))
            return 400;

        status = verifyResource(path, info);

        if (status != 0)
            return status;

        if (!S_ISREG(info.st_mode))
            return 403;

        if (std::remove(path.c_str()) != 0)
        {
            if (errno == ENOENT || errno == ENOTDIR)
                return 404;

            if (errno == EACCES || errno == EPERM || errno == EROFS)
                return 403;

            return 500;
        }

        data.statusCode = 204;
        data.body.clear();
        data.contentType.clear();
        data.closeConection = false;

        return 0;
    }

    int FileHandler::selectMethod(ResourceData& data, const ResolvedRoute& route,
        const HttpRequest& request)
    {
        if (request.method == "GET")
            return handleGet(data, route);
        else if (request.method == "POST")
            return handlePost(data, route, request);
        else if (request.method == "DELETE")
            return handleDelete(data, route);

        return 405;
    }
}
