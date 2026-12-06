#ifndef CGI_PREPARATION_HPP
#define CGI_PREPARATION_HPP

#include "RouteResolver.hpp"

namespace webserv
{
    struct PreparationData
    {
        int statusCode;
        std::string interpreter;
        std::string scriptPath;
        std::string script;

        std::vector<std::string> arguments;
        std::vector<std::string> environment;

        std::vector<char*> argv;
        std::vector<char*> envp;

        PreparationData() : statusCode(0) {}
    };
    
    class CGIPreparation
    {
    private:
        std::string getInterpreter(const ResolvedRoute& route) const;
        std::string convertToLower(const std::string& str);
        std::string convertToUpper(const std::string& str);
        std::string getScriptDirectory(const std::string& path);
        std::string getScript(const std::string& path);
        std::string prepareVariableNames(const std::string& name);
       
        
    public:
        CGIPreparation();
        ~CGIPreparation();

        void preparation(const HttpRequest& request,
                 const ResolvedRoute& route,
                 PreparationData& data);
    };
    
}

#endif
