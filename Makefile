NAME = program

CXX = c++
CXX_FLAGS = -Wall -Wextra -Werror -std=c++98

SRCS_DIR = srcs/

HTTP_INCLUDES = -I $(SRCS_DIR)http/includes/
HTTP_SRCS_DIR = http/srcs/
HTTP_FILES = Request.cpp \
             HttpResponse.cpp \
             ResponseFactory.cpp \
             StatusCodes.cpp \
             MimeTypes.cpp \
             PathUtils.cpp
HTTP_SRCS = $(addprefix $(HTTP_SRCS_DIR), $(HTTP_FILES))

SOCKETS_DIR = sockets/
SOCKETS_INCLUDES = -I $(SRCS_DIR)$(SOCKETS_DIR)/includes/
SOCKETS_SRCS_DIR = $(SOCKETS_DIR)srcs/
SOCKETS_FILES = Connection.cpp \
                EventLoop.cpp \
                Server.cpp \
                helper.cpp
SOCKETS_SRCS = $(addprefix $(SOCKETS_SRCS_DIR), $(SOCKETS_FILES))

INCLUDES_DIR = includes/
INCLUDES = -I $(INCLUDES_DIR) $(HTTP_INCLUDES) $(SOCKETS_INCLUDES)

SRCS_FILES = main.cpp \
             $(HTTP_SRCS) \
             $(SOCKETS_SRCS)
SRCS = $(addprefix $(SRCS_DIR), $(SRCS_FILES))

OBJS_DIR = .objs/
OBJS = $(patsubst $(SRCS_DIR)%.cpp, $(OBJS_DIR)%.o, $(SRCS))

$(OBJS_DIR)%.o: $(SRCS_DIR)%.cpp
	mkdir -p $(@D)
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
