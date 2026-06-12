NAME = program

CXX = c++
CXX_FLAGS = -Wall -Wextra -Werror -std=c++98

INCLUDES_DIR = includes/
INCLUDES = -I $(INCLUDES_DIR)

SRCS_DIR = srcs/
SRCS_FILES = main.cpp \
	     config_utils.cpp \
	     Parser.cpp \
	     Server.cpp \
	     Location.cpp \
	     Tokenizer.cpp \
	     Token.cpp \
	     ConfigException.cpp
SRCS = $(addprefix $(SRCS_DIR), $(SRCS_FILES))

OBJS_DIR = .objs/
OBJS = $(patsubst $(SRCS_DIR)%.cpp, $(OBJS_DIR)%.o, $(SRCS))

$(OBJS_DIR)%.o: $(SRCS_DIR)%.cpp
	mkdir -p $(OBJS_DIR)
	$(CXX) $(CXX_FLAGS) $(INCLUDES) -c $< -o $@

$(NAME): $(OBJS)
	$(CXX) $(CXX_FLAGS) $(INCLUDES) $(OBJS) -o $(NAME)

all: $(NAME)

clean:
	rm -rf $(OBJS_DIR)

fclean: clean
	rm -rf $(NAME)

re: fclean all

g: CXX_FLAGS += -g3
g: fclean
g: all

asan: CXX_FLAGS += -g3 -fsanitize=address
asan: fclean
asan: all

.PHONY: all clean fclean re g asan
