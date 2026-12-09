CXX = c++

FLAGS = -Wall -Werror -Wextra -std=c++98

INCLUDE = $(addprefix -I,$(shell find includes -type d))

NAME = webserv

SRC = main.cpp \
\
src/handler/ServerConfig.cpp \
src/handler/ConfigAux.cpp \
src/handler/config/ConfigLexer.cpp \
src/handler/config/TokenStream.cpp \
src/handler/config/ConfigParser.cpp \
src/handler/config/ServerParser.cpp \
src/handler/config/RouteParser.cpp \
src/handler/request/RequestHandler.cpp \
src/handler/request/RouteResolver.cpp \
src/handler/request/FileHandler.cpp \
src/handler/request/CGIHandler.cpp \
src/handler/request/CGIPreparation.cpp \
\
src/http/HttpParser_Body.cpp \
src/http/HttpParser_Headers.cpp \
src/http/HttpParser_RequestLine.cpp \
src/http/HttpParser_Utils.cpp \
src/http/HttpParser.cpp \
src/http/HttpResponseBuilder.cpp \
\
src/network/SocketManager.cpp \
src/network/helpersAuto.cpp \
src/network/sockets/ASocket.cpp \
src/network/sockets/CGISocket.cpp \
src/network/sockets/ClientSocket.cpp \
src/network/sockets/ListeningSocket.cpp

OBJ = $(SRC:.cpp=.o)

all: $(NAME)

$(NAME): $(OBJ)
	$(CXX) $(FLAGS) $(OBJ) -o $(NAME)

%.o: %.cpp
	$(CXX) $(FLAGS) $(INCLUDE) -c $< -o $@

clean:
	rm -rf $(OBJ)

fclean: clean
	rm -rf $(NAME)

re: fclean all

.PHONY: all clean fclean re
