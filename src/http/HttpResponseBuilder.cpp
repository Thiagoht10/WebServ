# include "../../includes/ModuleInterfaces.hpp"
# include <sstream>
# include <fstream>

namespace webserv
{
    SerializedResponse  HttpResponseBuilder::build(const    HttpRequest& request, const ResponseData& response) const {
        SerializedResponse result;
        std::ostringstream statusLine;
        bool    closeConnection = !request.keepAlive || response.closeConnection;

        statusLine  << request.version << " "
                    << response.statusCode << " "
                    << getStatusPhrase(response.statusCode) << "\r\n";
        result.bytes = statusLine.str();

        for (HttpHeaders::const_iterator it = response.headers.begin(); 
            it != response.headers.end(); ++it)
        {
            if (!HttpParser::isHeaderName(it->name, "CONTENT-LENGTH")
                && !HttpParser::isHeaderName(it->name, "CONNECTION"))
            {
                result.bytes.append(it->name);
                result.bytes.append(": ");
                result.bytes.append(it->value);
                result.bytes.append("\r\n");
            }
        }

        result.bytes.append("Content-Length: ");
        {
            std::ostringstream length;
            length << response.body.size();
            result.bytes.append(length.str());
        }
        result.bytes.append("\r\n");

        if (closeConnection)
            result.bytes.append("Connection: close\r\n");
        else if (request.version == "HTTP/1.0")
            result.bytes.append("Connection: keep-alive\r\n");
        
        result.bytes.append("\r\n");
        
        if (!HttpParser::compareTwoStringsCaseInsensitive(request.method, "HEAD")
            && response.statusCode != 204
            && response.statusCode != 304
            && (response.statusCode < 100 || response.statusCode >= 200))
                result.bytes.append(response.body);
        result.closeAfterSend = closeConnection;
        return result;
    }

    SerializedResponse  HttpResponseBuilder::buildError(int statusCode, bool closeConnection) const {
        SerializedResponse  result;
        std::ostringstream statusLine;
        std::ostringstream contentLength;
        std::string body;

        statusLine << "HTTP/1.1 " << statusCode << " " << getStatusPhrase(statusCode) << "\r\n";
        result.bytes = statusLine.str();
        result.bytes.append("Content-Type: text/html\r\n");
        result.bytes.append("Connection: ");
        if (closeConnection)
            result.bytes.append("close\r\n");
        else
            result.bytes.append("keep-alive\r\n");

        body = getErrorPage(statusCode);
        if (body.empty())
            body = "<html><body><h1>Error</h1></body></html>";
        contentLength << "Content-Length: " << body.size() << "\r\n\r\n";
        result.bytes.append(contentLength.str());
        result.bytes.append(body);
        result.closeAfterSend = closeConnection;

        return result;
    }

    SerializedResponse  HttpResponseBuilder::buildError(const ResponseData& response) const {
        SerializedResponse result;
        std::ostringstream statusLine;

        statusLine << "HTTP/1.1 " << response.statusCode << " " << getStatusPhrase(response.statusCode) << "\r\n";
        result.bytes = statusLine.str();
        for (HttpHeaders::const_iterator it = response.headers.begin();
            it != response.headers.end(); ++it)
        {
            if (!HttpParser::isHeaderName(it->name, "CONTENT-LENGTH")
                && !HttpParser::isHeaderName(it->name, "CONNECTION"))
            {
                result.bytes.append(it->name);
                result.bytes.append(": ");
                result.bytes.append(it->value);
                result.bytes.append("\r\n");
            }
        }

        result.bytes.append("Content-Length: ");
        {
            std::ostringstream length;
            length << response.body.size();
            result.bytes.append(length.str());
        }
        result.bytes.append("\r\n");
        if (response.closeConnection)
            result.bytes.append("Connection: close\r\n");
        else
            result.bytes.append("Connection: keep-alive\r\n");
        result.bytes.append("\r\n");
        result.bytes.append(response.body);
        result.closeAfterSend = response.closeConnection;
        
        return result;
    }

    static std::string  getStatusPhrase(int  errorCode) {
        switch (errorCode)
        {
            case 200: return "OK";
            case 201: return "Created";
            case 204: return "No Content";

            case 301: return "Moved Permanently";
            case 302: return "Found";
            case 304: return "Not Modified";

            case 400: return "Bad Request";
            case 401: return "Unauthorized";
            case 403: return "Forbidden";
            case 404: return "Not Found";
            case 405: return "Method not Allowed";
            case 406: return "Not Acceptable";
            case 408: return "Request Timeout";
            case 409: return "Conflict";
            case 410: return "Gone";
            case 411: return "Length Required";
            case 413: return "Content Too Large";
            case 414: return "URI Too Long";
            case 415: return "Unsupported Media Type";
            case 416: return "Range Not Satisfiable";
            case 417: return "Expectation Failed";
            case 418: return "I'm a Teapot";
            case 421: return "Misdirected Request";
            case 422: return "Unprocessable Content";
            case 426: return "Upgrade Required";
            case 429: return "Too Many Requests";
            case 431: return "Request Header Fields Too Large";

            case 500: return "Internal Server Error";
            case 501: return "Not Implemented";
            case 502: return "Bad Gateway";
            case 503: return "Service Unavailable";
            case 504: return "Gateway Timeout";
            case 505: return "HTTP Version Not Supported";

            default: return "Unknown";
        }
    }
    
    std::string HttpResponseBuilder::getErrorPage(int statusCode) const {
        std::ostringstream filename;
        std::ifstream file;
        std::string line;
        std::string body;

        filename << "../../www/errors" << statusCode << ".html";
        file.open(filename.str().c_str());
        if (!file.is_open())
            return "";
        while (std::getline(file, line))
        {
            body.append(line);
            body.append("\n");
        }
        file.close();

        return body;
    }
}