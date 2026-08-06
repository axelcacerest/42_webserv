NAME = webserv

CXX = c++
CXX_FLAGS = -Wall -Wextra -Werror -std=c++98 -MMD -MP

SRCS_DIR = srcs/

HTTP_INCLUDES = -I $(SRCS_DIR)http/includes/
HTTP_SRCS_DIR = http/srcs/
HTTP_FILES = Request.cpp \
             HttpResponse.cpp \
             ResponseFactory.cpp \
             StatusCodes.cpp \
             MimeTypes.cpp \
             PathUtils.cpp \
			 HttpUtils.cpp \
			 SessionManager.cpp \
			 SpillManager.cpp
HTTP_SRCS = $(addprefix $(HTTP_SRCS_DIR), $(HTTP_FILES))

SOCKETS_DIR = sockets/
SOCKETS_INCLUDES = -I $(SRCS_DIR)$(SOCKETS_DIR)/includes/
SOCKETS_SRCS_DIR = $(SOCKETS_DIR)srcs/
SOCKETS_FILES = Connection.cpp \
                EventLoop.cpp \
                ListenSocket.cpp \
                helper.cpp
SOCKETS_SRCS = $(addprefix $(SOCKETS_SRCS_DIR), $(SOCKETS_FILES))

CGI_DIR = cgi/
CGI_INCLUDES = -I $(SRCS_DIR)$(CGI_DIR)includes/
CGI_SRCS_DIR = $(CGI_DIR)srcs/
CGI_FILES = CgiHandler.cpp
CGI_SRCS = $(addprefix $(CGI_SRCS_DIR), $(CGI_FILES))

ROUTER_DIR = router/
ROUTER_INCLUDES = -I $(SRCS_DIR)$(ROUTER_DIR)includes/
ROUTER_SRCS_DIR = $(ROUTER_DIR)srcs/
ROUTER_FILES = Router.cpp
ROUTER_SRCS = $(addprefix $(ROUTER_SRCS_DIR), $(ROUTER_FILES))

CONFIG_DIR = config/
CONFIG_INCLUDES = -I $(SRCS_DIR)$(CONFIG_DIR)includes/
CONFIG_SRCS_DIR = $(CONFIG_DIR)srcs/
CONFIG_FILES = config_utils.cpp ConfigException.cpp Location.cpp \
				Parser.cpp Server.cpp Token.cpp Tokenizer.cpp
CONFIG_SRCS = $(addprefix $(CONFIG_SRCS_DIR), $(CONFIG_FILES))

INCLUDES_DIR = includes/
INCLUDES = -I $(INCLUDES_DIR) $(HTTP_INCLUDES) $(SOCKETS_INCLUDES) $(CGI_INCLUDES) $(ROUTER_INCLUDES) $(CONFIG_INCLUDES)

SRCS_FILES = main.cpp \
			 utils.cpp \
             $(HTTP_SRCS) \
             $(SOCKETS_SRCS) \
             $(CGI_SRCS) \
             $(ROUTER_SRCS) \
             $(CONFIG_SRCS)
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

-include $(OBJS:.o=.d)