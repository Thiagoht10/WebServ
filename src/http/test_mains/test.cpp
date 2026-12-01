# include "../../../includes/ModuleInterfaces.hpp"
# include <iostream>

# define REQUEST "POST /api/users?name=tiago HTTP/1.0\r\nHost: localhost:8080\r\nUser-Agent: WebservTester/1.0\r\nAccept: application/json\r\nAccept-Language: en-US,en;q=0.9\r\nConnection: keep-alive\r\n\r\n"

int main()
{
    webserv::HttpHeaders::iterator it;
    std::string data = REQUEST;
    webserv::HttpParser parser(1048576);
    webserv::ParseResult result;
    webserv::HttpRequest request;

    result = parser.feed(REQUEST, data.size());
    if (result.state == webserv::PARSE_COMPLETE)
    {
        request = parser.request();
        std::cout << request.method << std::endl << request.target << std::endl << request.version << std::endl;
        for (it = request.headers.begin(); it != request.headers.end(); ++it)
            std::cout << it->name << ": " << it->value << std::endl;
    }
    return 0;
}