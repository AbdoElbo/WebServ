NAME		:=	Webserv
CC			:=	c++
CC_FLAGS	:=	-Wall -Wextra -Werror -g -std=c++20 -O0 -fsanitize=address -fno-omit-frame-pointer
SRC_DIR		:=	src
OBJ_DIR		:=	build
SRC			:=	main.cpp \
				HttpRequestParser.cpp \
				helper_func.cpp \
				WebServSocket.cpp \
				Router.cpp \
				RoutingErrorpages.cpp \
				RoutingHelper.cpp \
				MyTest.cpp\
				Parser.cpp \
			 	Tokenizer.cpp

OBJ			:=	$(addprefix $(OBJ_DIR)/,$(SRC:.cpp=.o))
DEP			:=	$(OBJ:%.o=%.d)
HEADERS		:=	-I include/
VPATH		:=	$(SRC_DIR)

all : $(NAME)

$(NAME) : $(OBJ)
	$(CC) $(CC_FLAGS) $(HEADERS) $(OBJ) -o $(@)

$(OBJ_DIR)/%.o : %.cpp | build
	$(CC) $(CC_FLAGS) -MMD -o $@ -c $< $(HEADERS)

build :
	mkdir -p $(OBJ_DIR)

clean :
	rm -rf $(OBJ_DIR)

fclean : clean
	rm -f $(NAME)

re : fclean all

-include $(DEP)

.PHONY : all clean re fclean
