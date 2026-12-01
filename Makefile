CXX = c++

FLAGS = -Wall -Werror -Wextra -std=c++98

INCLUDE = $(addprefix -I,$(shell find includes -type d))

NAME = webserv

SRC = main.cpp \
src/handler/config/ConfigLexer.cpp src/handler/ServerConfig.cpp \
src/handler/config/TokenStream.cpp src/handler/ConfigAux.cpp \
src/handler/config/ConfigParser.cpp src/handler/config/ServerParser.cpp \
src/handler/config/RouteParser.cpp \
src/Webserv.cpp \
src/network/ASocket.cpp src/network/CGISocket.cpp \
src/network/ClientSocket.cpp src/network/ListeningSocket.cpp \
src/network/helpersAuto.cpp
src/handler/request/RequestHandler.cpp \
src/handler/request/RouteResolver.cpp \
src/handler/request/FileHandler.cpp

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
