#include "CGIPreparation.hpp"
#include <sstream>

namespace webserv
{
    CGIPreparation::CGIPreparation()
    {}

    CGIPreparation::~CGIPreparation()
    {}

    std::string CGIPreparation::getInterpreter(const ResolvedRoute& route) const
    {
        std::string result;
        std::string path = route.phisicalPath;
        const std::map<std::string, std::string>& interpretesMap = 
            route.config->cgiInterpreters;
    
        size_t      dot;
        size_t      slash;
        std::string extension;

        slash = path.find_last_of('/');
        dot = path.find_last_of('.');

        if (dot == std::string::npos || (slash != std::string::npos && dot < slash))
            return result;

        extension = path.substr(dot);

        std::map<std::string, std::string>::const_iterator it;

        it = interpretesMap.find(extension);
        if (it == interpretesMap.end())
            return result;

        result = it->second;

        return result;
    }

    std::string CGIPreparation::convertToLower(const std::string& str)
    {
        std::string result;

        for (size_t i = 0; i < str.size(); i++)
        {
            result += static_cast<char>(std::tolower(static_cast<unsigned char>(str[i])));
        }

        return result;
    }

    std::string CGIPreparation::convertToUpper(const std::string& str)
    {
        std::string result;

        for (size_t i = 0; i < str.size(); i++)
        {
            result += static_cast<char>(std::toupper(static_cast<unsigned char>(str[i])));
        }

        return result;        
    }

    std::string CGIPreparation::getScriptDirectory(const std::string& path)
    {
        std::string result;

        if (path.empty())
            return result;

        size_t slash = path.find_last_of('/');
        if (slash == path.npos)
            return ".";

        if (slash == 0)
            return "/";
            
        result = path.substr(0, slash);

        return result;
    }

    std::string CGIPreparation::getScript(const std::string& path)
    {
        std::string result;

        if (path.empty())
            return result;

        size_t slash = path.find_last_of('/');
        if (slash == path.npos)
            return path;
            
        result = path.substr(slash + 1);

        return result;
    }

    std::string CGIPreparation::prepareVariableNames(const std::string& name)
    {
        std::string result = "HTTP_";
        
        result += convertToUpper(name);

        for (size_t i = 0; i < result.size(); i++)
        {
            if (result[i] == '-')
                result[i] = '_';
        }

        result += '=';

        return result;
        
    }

    void    CGIPreparation::preparation(const HttpRequest& request,
                 const ResolvedRoute& route,
                 PreparationData& data)
    {
        data.arguments.clear();
        data.environment.clear();
        data.envp.clear();
        data.argv.clear();
        data.statusCode = 0;

        data.interpreter = getInterpreter(route);

        if (data.interpreter.empty())
        {
            data.statusCode = 500;
            return;
        }

        data.scriptPath = getScriptDirectory(route.phisicalPath);
        if (data.scriptPath.empty())
        {
            data.statusCode = 500;
            return;
        }

        data.script = getScript(route.phisicalPath);
        if (data.script.empty())
        {
            data.statusCode = 500;
            return;
        }

        data.arguments.push_back(data.interpreter);
        data.arguments.push_back(data.script);

        std::stringstream length;
        length << request.body.size();

        data.environment.push_back("GATEWAY_INTERFACE=CGI/1.1");
        data.environment.push_back("REQUEST_METHOD=" + request.method);
        data.environment.push_back("QUERY_STRING=" + route.query);
        data.environment.push_back("SERVER_PROTOCOL=" + request.version);
        data.environment.push_back("CONTENT_LENGTH=" + length.str());
        data.environment.push_back("SCRIPT_NAME=" + route.path);
        data.environment.push_back("PATH_INFO=" + route.path);
        data.environment.push_back("REQUEST_URI=" + request.target);

        for (size_t i = 0; i < request.headers.size(); i++)
        {
            if (convertToLower(request.headers[i].name) == "content-type")
            {
                data.environment.push_back("CONTENT_TYPE=" + request.headers[i].value);
                continue;
            }
            else if (convertToLower(request.headers[i].name) != "content-length")
            {
                std::string name = prepareVariableNames(request.headers[i].name);
                std::string value = request.headers[i].value;
                data.environment.push_back(name + value);
            }
        }

        for (size_t i = 0; i < data.arguments.size(); i++)
        {
            data.arguments[i].push_back('\0');
            data.argv.push_back(&data.arguments[i][0]);
        }

        data.argv.push_back(NULL);
        
        for (size_t i = 0; i < data.environment.size(); i++)
        {
            data.environment[i].push_back('\0');
            data.envp.push_back(&data.environment[i][0]);
        }

        data.envp.push_back(NULL);
    }
}
