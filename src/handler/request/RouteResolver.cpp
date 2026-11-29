#include "RouteResolver.hpp"
#include <sstream>

namespace
{
    int hexaValue(char c)
    {
        if (c >= '0' && c <= '9')
            return c - '0';
        else if (c >= 'a' && c <= 'f')
            return c - 'a' + 10;
        else if (c >= 'A' && c <= 'F')
            return c - 'A' + 10;
        return -1;
    }
}

namespace webserv
{
    struct RouteResolver::Impl
    {
        std::string path;
        std::string query;
    };

    RouteResolver::RouteResolver()
        : _impl(new Impl())
    {}

    RouteResolver::~RouteResolver()
    {
        delete _impl;
    }

    ResolvedRoute   RouteResolver::resolve(const HttpRequest& request,
            const ServerConfig& config)
    {
        ResolvedRoute route;
        int status = 0;

        status = extractPathQuery(request);
        if (status != 0)
        {
            route.httpStatus = status;
            return route;
        }
        route = selectRoute(config);

        return route;
    }

    int    RouteResolver::extractPathQuery(const HttpRequest& request)
    {
        std::string target;
        std::string tmpPath;
        size_t      pos;

        target = request.target;

        pos = target.find('?');
        if (pos == std::string::npos)
        {
            tmpPath = target;
            _impl->query.clear();
        }
        else
        {
            tmpPath = target.substr(0, pos);            
            _impl->query = target.substr(pos + 1);
        }

        return decodePath(tmpPath, _impl->path);
    }

    int RouteResolver::decodePath(const std::string& encoded, std::string& decoded)
    {
        std::string result;

        for (size_t i = 0; i < encoded.size(); i++)
        {
            if (encoded[i] != '%')
            {
                if (encoded[i] == '\0')
                    return 400;
                
                result += encoded[i];
                continue;
            }

            if (encoded.size() - i < 3)
                return 400;

            int high = hexaValue(encoded[i + 1]);
            int low = hexaValue(encoded[i + 2]);

            if (high == -1 || low == -1)
                return 400;

            int byte = high * 16 + low;

            if (byte == 0 || byte == '/')
                return 400;

            result += static_cast<char>(byte);
            i += 2;
        }

        decoded.swap(result);
        return 0;
    }

    ResolvedRoute    RouteResolver::selectRoute(const ServerConfig& config)
    {
        ResolvedRoute route;
        route.path = _impl->path;
        route.query = _impl->query;

        size_t longest = 0;

        for (size_t i = 0; i < config.routes.size(); i++)
        {
            const std::string&  prefix = config.routes[i].path;
            const std::string&  path = _impl->path;

            bool    matches = false;

            if (prefix == "/" || path == prefix)
                matches = true;

            else if (path.size() > prefix.size() 
                && path.compare(0, prefix.size(), prefix) == 0)
            {
                if (prefix[prefix.size() - 1] == '/' || path[prefix.size()] == '/')
                    matches = true;
            }

            if (matches && prefix.size() > longest)
            {
                route.config = &config.routes[i];
                longest = prefix.size();
            }
        }

        if (route.config == NULL)
            route.httpStatus = 404;

        return route;                
    }

    HandlerResult RouteResolver::redirect(const ResolvedRoute& route, 
                const HttpRequest& request)
    {
        HandlerResult result;

        result.state = HANDLER_READY;

        result.response.statusCode = route.config->redirectStatus;
        result.response.body.clear();
        result.response.closeConnection = !request.keepAlive;

        HttpHeader header;
        header.name = "Location";
        header.value = route.config->redirectTarget;

        result.response.headers.push_back(header);

        return result;
    }

    bool    RouteResolver::verifyAllowedMethods(const ResolvedRoute& route,
            const HttpRequest& request)
    {
        std::vector<std::string> methods = route.config->allowedMethods;

        for (size_t i = 0; i < methods.size(); i++)
        {
            if (request.method == methods[i])
                return true;
        }
        
        return false;
    }

    std::string RouteResolver::getAllowedMethods(const ResolvedRoute& route)
    {
        std::ostringstream stream;

        stream << "\"";

        for (size_t i = 0; i < route.config->allowedMethods.size(); i++)
        {
            if (i != 0)
                stream << ",";

            stream << route.config->allowedMethods[i];
        }

        stream << "\"";

        return stream.str();        
    }

    void    RouteResolver::resolvePhisicalPath(ResolvedRoute& route)
    {
        std::string pathWithoutPrefix;

        pathWithoutPrefix = route.path.substr(route.config->path.size());

        if (!verifyAddressSegments(pathWithoutPrefix))
        {
            route.phisicalPath.clear();
            route.httpStatus = 403;
            return;
        }

        if (!pathWithoutPrefix.empty()
                &&pathWithoutPrefix[0] != '/'
                && route.config->root[route.config->root.size() - 1] != '/')
        {
            pathWithoutPrefix.insert(pathWithoutPrefix.begin(), '/');
        }
        
        route.phisicalPath = route.config->root + pathWithoutPrefix;
        return;
    }

    bool    RouteResolver::verifyAddressSegments(const std::string& path)
    {
        std::istringstream stream(path);
        std::vector<std::string> pathElements;
        std::string element;

        while (std::getline(stream, element, '/'))
        {
            if (element.empty() || element == ".")
                continue;

            if (element == "..")
            {
                if (pathElements.empty())
                    return false;

                pathElements.pop_back();
            }
            else
                pathElements.push_back(element);
        }

        return true;
    }
}