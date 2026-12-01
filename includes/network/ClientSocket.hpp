#ifndef CLIENTSOCKET_HPP
# define CLIENTSOCKET_HPP

#include "ModuleInterfaces.hpp"
#include "ASocket.hpp"
#include <iostream>
#include <sys/types.h>
#include <sys/socket.h>

namespace webserv
{
    // class ClientSocket : public ASocket
    // {
    // public:
    //     // Assume a posse do socket fornecido. Inicializa estado, FDs e
    //     // contadores; a implementacao do destrutor deve libertar recursos.
    //     // Guarda a configuracao do listener e inicializa parser com
    //     // config.maxBodyBytes. A configuracao deve sobreviver ao cliente.
    //     ClientSocket(int socketFd, const ServerConfig& config);
    //     ~ClientSocket();

    //     // Ponteiro nao proprietario, sempre valido; nao apagar nem substituir.
    //     const ServerConfig* config;
    //     // Ligacao TCP com o cliente; nao confundir com os pipes do CGI.
    //     int                socketFd;
    //     ClientState        state;
    //     HttpParser         parser;
    //     RequestHandler     handler;
    //     // Bytes recebidos que feed() ainda nao consumiu, incluindo eventual
    //     // inicio da requisicao seguinte. Remover apenas consumed bytes.
    //     std::string        unreadBytes;
    //     // Buffer mantido vivo durante todos os envios parciais.
    //     SerializedResponse outgoing;
    //     // send() deve usar bytes + bytesSent e size - bytesSent.
    //     // Incrementar apenas pelo numero positivo devolvido por send().
    //     // Ao atingir outgoing.bytes.size(), a resposta foi toda enviada.
    //     std::size_t        bytesSent;

    //     CgiJob             cgi;
    //     // Copia do corpo descodificado a enviar ao stdin do CGI.
    //     // Mesmo um corpo vazio exige fechar inputFd para sinalizar EOF.
    //     std::string        cgiInput;
    //     // Progresso independente de bytesSent: refere-se ao pipe do CGI,
    //     // enquanto bytesSent refere-se a resposta enviada ao cliente TCP.
    //     std::size_t        cgiBytesSent;

    //     // Monitorizar escrita apenas enquanto existirem bytes pendentes;
    //     // monitorizar leitura da saida CGI enquanto outputFd estiver ativo.
    //     // A prontidao do poll nao garante transferencia completa: guardar
    //     // sempre o progresso e regressar ao event loop quando necessario.
    //     // Para keep-alive, apos o envio preparar novo estado de requisicao,
    //     // incluindo parser/handler, preservando os bytes ainda nao consumidos.
    //     // Participante 1 possui/fecha socket e FDs CGI recebidos.
    //     // FDs inativos: -1; pid inativo: -1; contadores iniciais: 0.
    //     // Remove FDs do poll antes de fechar e marca-os como -1.
    //     // Fecha inputFd ao terminar o corpo para sinalizar EOF ao CGI.
    //     // Recolhe o filho com waitpid(WNOHANG), sem bloquear o event loop.
    //     // Em cancelamento/timeout/desconexao, termina e recolhe o filho.
    //     // O participante 1 controla prazos de leitura, CGI e envio.
    //     // Timeout CGI e notificado por onCgiFailure(CGI_TIMEOUT).
    //     // Sockets (incluindo listeners) e pipes usam o mesmo poll().
    //     // Leitura/escrita exige prontidao indicada previamente pelo poll;
    //     // nao consultar errno para decidir comportamento apos essas operacoes.
    //     // Arquivos regulares dispensam notificacoes de prontidao.

    // private:
    //     ClientSocket(const ClientSocket&);
    //     ClientSocket& operator=(const ClientSocket&);
    // };


    // enum ClientState
    // {
    //     CLIENT_READING_REQUEST,
    //     CLIENT_PROCESSING_REQUEST,
    //     CLIENT_WAITING_CGI,
    //     CLIENT_WRITING_RESPONSE
    // };

    class ClientSocket : public ASocket
    {
    public:
        ClientState state;

        struct sockaddr_storage their_addr;
        socklen_t               addr_size;

        std::string         unreadBytes;
        HttpParser          parser; //class
        ParseResult         result;
        HttpRequest         request;

        RequestHandler      handler; //class
        HandlerResult       handler_result;
        //ResponseData        response_data;

        HttpResponseBuilder builder; //class
        SerializedResponse  response;

        ClientSocket(const ServerConfig& config, int socketFd);
        ~ClientSocket();

        void handleEvent(Webserv &data, uint32_t events);
        void readRequest(Webserv &data);
        void processRequest(Webserv &data);
        void writeResponse(Webserv &data);

        void changeState(Webserv &data, ClientState state);
        void implode(Webserv &data);
    
    private:
        ClientSocket(const ClientSocket &);
        ClientSocket & operator=(const ClientSocket &);
    };
    std::ostream & operator<<(std::ostream & o, const ClientSocket & i);
}

#endif
