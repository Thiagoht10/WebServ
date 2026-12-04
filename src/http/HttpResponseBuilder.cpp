# include "../../includes/ModuleInterfaces.hpp"
# include <sstream>

namespace webserv
{
    SerializedResponse  HttpResponseBuilder::build(const    HttpRequest& request, const ResponseData& response) const {
        // HttpHeaders::const_iterator it;
        (void)request; (void)response;
        SerializedResponse result;
        // std::ostringstream statusLine;

        // statusLine  << request.version << " "
        //             << response.statusCode << " "
        //             << getStatusPhrase(response.statusCode) << "\r\n";
        // result.bytes = statusLine.str();

        // it = response.headers.begin();
        // for (; it != response.headers.end(); ++it)
        // {
        //     if (!HttpParser::isHeaderName(it->name, "CONTENT-LENGTH")
        //         && !HttpParser::isHeaderName(it->name, "CONNECTION"))
        //     {
        //         result.bytes.append(it->name);
        //         result.bytes.append(" ");
        //         result.bytes.append(it->value);
        //         result.bytes.append("\r\n");
        //     }
        // }
        return (result);
    }

    SerializedResponse  HttpResponseBuilder::buildError(int statusCode, bool closeConnection) const {
        (void)statusCode; (void)closeConnection;
        return SerializedResponse();
    }

    SerializedResponse  HttpResponseBuilder::buildError(const ResponseData& response) const {
        (void)response;
        return SerializedResponse();
    }

    // static std::string  getStatusPhrase(int  errorCode) {
    //     switch (errorCode)
    //     {
    //         case 200: return "OK";
    //         case 201: return "Created";
    //         case 204: return "No Content";

    //         case 301: return "Moved Permanently";
    //         case 302: return "Found";
    //         case 304: return "Not Modified";

    //         case 400: return "Bad Request";
    //         case 401: return "Unauthorized";
    //         case 403: return "Forbidden";
    //         case 404: return "Not Found";
    //         case 405: return "Method not Allowed";
    //         case 406: return "Not Acceptable";
    //         case 408: return "Request Timeout";
    //         case 409: return "Conflict";
    //         case 410: return "Gone";
    //         case 411: return "Length Required";
    //         case 413: return "Content Too Large";
    //         case 414: return "URI Too Long";
    //         case 415: return "Unsupported Media Type";
    //         case 416: return "Range Not Satisfiable";
    //         case 417: return "Expectation Failed";
    //         case 418: return "I'm a Teapot";
    //         case 421: return "Misdirected Request";
    //         case 422: return "Unprocessable Content";
    //         case 426: return "Upgrade Required";
    //         case 429: return "Too Many Requests";
    //         case 431: return "Request Header Fields Too Large";

    //         case 500: return "Internal Server Error";
    //         case 501: return "Not Implemented";
    //         case 502: return "Bad Gateway";
    //         case 503: return "Service Unavailable";
    //         case 504: return "Gateway Timeout";
    //         case 505: return "HTTP Version Not Supported";

    //         default: return "Unknown";
    //     }
    // }    
}