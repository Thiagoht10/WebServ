#include "ModuleInterfaces.hpp"
#include "ServerConfig.hpp"
#include "RouteResolver.hpp"
#include "FileHandler.hpp"
#include <sstream>
#include <fstream>
#include <stdlib.h>

namespace webserv
{
    namespace
    {
        std::string    trim(const std::string& value)
        {
            std::string filteredValue;
            size_t  first = value.find_first_not_of(" \t");

            if (first == value.npos)
                return filteredValue;

            size_t  last = value.find_last_not_of(" \t");

            filteredValue = value.substr(first, last - first + 1);

            return filteredValue;
        }

        std::string convertToLower(const std::string& str)
        {
            std::string result;

            for (size_t i = 0; i < str.size(); i++)
            {
                result += static_cast<char>(std::tolower(static_cast<unsigned char>(str[i])));
            }

            return result;
        }

        bool    isCGI(const ResolvedRoute& route)
        {
            std::string path = route.phisicalPath;

            size_t slash = path.find_last_of('/');
            size_t dot = path.find_last_of('.');

            if (dot != path.npos && (slash == path.npos || dot > slash))
            {
                const std::map<std::string, std::string>& interpreters = route.config->cgiInterpreters;

                if (interpreters.find(path.substr(dot)) != interpreters.end())
                    return true;
            }

            return false;
        }

        bool    parseCgiResponse(const std::string& cgiOutput, ResponseData& response)
        {
            response.statusCode = 200;
            response.closeConnection = false;
            response.headers.clear();
            response.body.clear();
            size_t crlf = cgiOutput.find("\r\n\r\n");
            size_t lf = cgiOutput.find("\n\n");
            size_t split = crlf < lf ? crlf : lf;
            bool    foundContentType = false;

            if (split == std::string::npos)
                return false;

            std::istringstream headers(cgiOutput.substr(0, split));
            std::string line;

            bool    foundStatus = false;

            while (std::getline(headers, line))
            {
                if (!line.empty() && line[line.size() - 1] == '\r')
                    line.erase(line.size() - 1);

                size_t pos = line.find(':');
                if (pos == line.npos || pos == 0)
                    return false;

                std::string name = convertToLower(trim(line.substr(0, pos)));
                std::string value = trim(line.substr(pos + 1));

                if (name.empty())
                    return false;

                if (name == "status")
                {
                    if (foundStatus)
                        return false;
                    
                    foundStatus = true;
                
                    std::istringstream ss(value);
                    std::string code;

                    ss >> code;
                    if (code.size() != 3
                            || code.find_first_not_of("0123456789") != std::string::npos)
                        return false;

                    int status;
                    std::istringstream converter(code);
                    converter >> status;

                    if (status < 200 || status > 599)
                        return false;
                    
                    response.statusCode = status;
                    continue;
                }

                if (convertToLower(name) == "content-type" && !value.empty())
                    foundContentType = true;

                HttpHeader header;
                header.name = name;
                header.value = value;
                response.headers.push_back(header);
            }

            const size_t separatorSize = split == crlf ? 4 : 2;
            response.body.assign(cgiOutput, split + separatorSize,
                                 std::string::npos);
            
            if (!foundContentType)
                return false;
            
            return true;
        }
    }
    struct  RequestHandler::Impl
    {
        ResolvedRoute   route;
        ResourceData    data;

        std::string cgiOutput;
        bool        cgiEof;
        bool        cgiExited;
        bool        cgiFailed;
        int         cgiExitStatus;
        CgiFailure  cgiFailureReason;

        ServerConfig config;

        Impl()
            : cgiEof(false),
            cgiExited(false),
            cgiFailed(false),
            cgiExitStatus(0),
            cgiFailureReason(CGI_IO_ERROR)
        {}
    };

    RequestHandler::RequestHandler()
        : _impl(new Impl())
    {}

    RequestHandler::~RequestHandler()
    {
        delete _impl;
    }

    HandlerResult   RequestHandler::handle(const HttpRequest& request,
            const ServerConfig& config)
    {
        RouteResolver   resolver;
        HandlerResult   result;
        FileHandler     file;
        CGIHandler      cgi;
        int status;

        _impl->route = resolver.resolve(request, config);

        if (_impl->route.httpStatus != 0)
        {
            result.state = HANDLER_ERROR;
            result.response = makeError(_impl->route.httpStatus, config);
            return result;
        }

        if (_impl->route.config->redirectStatus != 0)
            return resolver.redirect(_impl->route, request);

        if (!resolver.verifyAllowedMethods(_impl->route, request))
        {
            result.state = HANDLER_ERROR;
            result.response = makeError(405, config);

            HttpHeader header;
            header.name = "Allow";
            header.value = resolver.getAllowedMethods(_impl->route);

            result.response.headers.push_back(header);
            return result;
        }

        resolver.resolvePhisicalPath(_impl->route);
        if (_impl->route.httpStatus != 0)
        {
            result.state = HANDLER_ERROR;
            result.response = makeError(403, config);
            return result;
        }

        if (isCGI(_impl->route))
        {
            _impl->config = config;
            result = cgi.start(request, _impl->route);
            if (result.state == HANDLER_ERROR)
                result.response = makeError(result.response.statusCode, config);

            return result;
        }

        status = file.selectMethod(_impl->data, _impl->route, request);
        if (status != 0)
        {
            result.state = HANDLER_ERROR;
            result.response = makeError(status, config);
            return result;
        }

        HttpHeader header;
        header.name = "Content-Type";
        header.value = _impl->data.contentType;

        result.state = HANDLER_READY;
        result.response.statusCode = _impl->data.statusCode;
        result.response.body = _impl->data.body;
        result.response.closeConnection = !request.keepAlive || _impl->data.closeConection;
        result.response.headers.push_back(header);

        return result;
    }

    ResponseData    RequestHandler::makeError(int statusCode,
            const ServerConfig& config) const
    {
        ResponseData        response;
        std::ostringstream  html;
        std::string         path;
        std::string         content;

        response.closeConnection = true;
        response.statusCode = statusCode;

        html << "<!DOCTYPE html>" 
            << "<html><head><title>" << statusCode << "</title></head>"
            << "<body><h1>" << statusCode << "</h1></body></html>";

        std::map<int, std::string>::const_iterator it;

        content = html.str();

        it = config.errorPages.find(statusCode);
        if (it != config.errorPages.end())
        {
            path = it->second;

            std::ifstream file(path.c_str(), file.binary);
            if (file.is_open())
            {
                std::ostringstream buffer;
                buffer << file.rdbuf();

                if (!buffer.bad())
                    content = buffer.str();
            }
        }

        HttpHeader header;

        header.name = "Content-Type";
        header.value = "text/html";

        response.body = content;
        response.headers.push_back(header);

        return response;
    }

    void    RequestHandler::reset()
    {
        *_impl = Impl();
    }

    void    RequestHandler::onCgiOutput(const char* data, std::size_t size)
    {
        if (size == 0)
            return;

        _impl->cgiOutput.append(data, size);
    }

    void    RequestHandler::onCgiOutputEof()
    {
        _impl->cgiEof = true;
    }

    void    RequestHandler::onCgiExit(int waitStatus)
    {
        _impl->cgiExitStatus = waitStatus;
        _impl->cgiExited = true;
    }

    void    RequestHandler::onCgiFailure(CgiFailure reason)
    {
        _impl->cgiFailureReason = reason;
        _impl->cgiFailed = true;
    }

    HandlerResult   RequestHandler::pollResult() const
    {
        HandlerResult result;

        if (_impl->cgiFailed)
        {
            int code = 500;

            if (_impl->cgiFailureReason == CGI_IO_ERROR)
                code = 502;
            else if (_impl->cgiFailureReason == CGI_TIMEOUT)
                code = 504;
            
            result.state = HANDLER_ERROR;
            result.response = makeError(code, _impl->config);
            return result;
        }
        if (_impl->cgiExited)
        {
            if (WIFEXITED(_impl->cgiExitStatus))
            {
                int exitCode = WEXITSTATUS(_impl->cgiExitStatus);

                if (exitCode != 0)
                {
                    result.state = HANDLER_ERROR;
                    result.response = makeError(500, _impl->config);
                    return result;
                }
            }
            if (WIFSIGNALED(_impl->cgiExitStatus))
            {
                result.state = HANDLER_ERROR;
                result.response = makeError(500, _impl->config);
                return result;
            }
        }

        if (!_impl->cgiExited || !_impl->cgiEof)
        {
            result.state = HANDLER_CGI_PENDING;
            return result;
        }

        if (!parseCgiResponse(_impl->cgiOutput, result.response))
        {
            result.state = HANDLER_ERROR;
            result.response = makeError(502, _impl->config);
            return result;
        }

        result.state = HANDLER_READY;
        return result;

    }
}
