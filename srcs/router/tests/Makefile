NAME = router_test_suite

CXX = c++
CXX_FLAGS = -Wall -Wextra -Werror -std=c++98 -g

INCLUDES = -I ../includes -I ../../http/includes -I ../../config/includes

SRCS = router_tests.cpp ../srcs/Router.cpp ../../http/srcs/Request.cpp ../../http/srcs/PathUtils.cpp
OBJS = $(SRCS:.cpp=.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXX_FLAGS) $(OBJS) -o $(NAME)

%.o: %.cpp
	$(CXX) $(CXX_FLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)
	rm -rf /tmp/www

re: fclean all

.PHONY: all clean fclean re
