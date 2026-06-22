NAME = http

CXX       = c++
CXX_FLAGS = -Wall -Wextra -Werror -std=c++98

INCLUDES_DIR = includes/
INCLUDES     = -I $(INCLUDES_DIR)

SRCS_DIR   = srcs/
LIB_FILES  = PathUtils.cpp Request.cpp StatusCodes.cpp MimeTypes.cpp HttpResponse.cpp ResponseFactory.cpp
LIB_SRCS   = $(addprefix $(SRCS_DIR), $(LIB_FILES))
SRCS_FILES = main.cpp $(LIB_FILES)
SRCS       = $(addprefix $(SRCS_DIR), $(SRCS_FILES))

OBJS_DIR  = .objs/
OBJS      = $(patsubst $(SRCS_DIR)%.cpp, $(OBJS_DIR)%.o, $(SRCS))
LIB_OBJS  = $(patsubst $(SRCS_DIR)%.cpp, $(OBJS_DIR)%.o, $(LIB_SRCS))

# Test binaries
TEST_DIR     = http_tests/
TEST_BIN_DIR = .test_bins/

TEST_REQUEST_SRC  = $(TEST_DIR)requestTest.cpp
TEST_UTILS_SRC    = $(TEST_DIR)percentDecodeTest.cpp
TEST_RESPONSE_SRC = $(TEST_DIR)responseTest.cpp
TEST_FACTORY_SRC  = $(TEST_DIR)factoryTest.cpp
TEST_MOCK_SRC     = $(TEST_DIR)mockConnectionTest.cpp

TEST_REQUEST_BIN  = $(TEST_BIN_DIR)test_request
TEST_UTILS_BIN    = $(TEST_BIN_DIR)test_utils
TEST_RESPONSE_BIN = $(TEST_BIN_DIR)test_response
TEST_FACTORY_BIN  = $(TEST_BIN_DIR)test_factory
TEST_MOCK_BIN     = $(TEST_BIN_DIR)test_mock

$(OBJS_DIR)%.o: $(SRCS_DIR)%.cpp
	mkdir -p $(OBJS_DIR)
	$(CXX) $(CXX_FLAGS) $(INCLUDES) -c $< -o $@

$(NAME): $(OBJS)
	$(CXX) $(CXX_FLAGS) $(INCLUDES) $(OBJS) -o $(NAME)

# Build and run Request parser tests (with AddressSanitizer for leak detection)
test-request: $(LIB_OBJS)
	@mkdir -p $(TEST_BIN_DIR)
	$(CXX) $(CXX_FLAGS) -g3 -fsanitize=address,undefined $(INCLUDES) \
		$(LIB_SRCS) $(TEST_REQUEST_SRC) -o $(TEST_REQUEST_BIN)
	@echo "\n\033[1;33m>>> Running: Request Parser Tests (ASAN+UBSAN enabled) <<<\033[0m"
	@$(TEST_REQUEST_BIN); \
		EXIT=$$?; \
		if [ $$EXIT -eq 0 ]; then \
			echo "\033[1;32m>>> test-request PASSED <<<\033[0m\n"; \
		else \
			echo "\033[1;31m>>> test-request FAILED (exit $$EXIT) <<<\033[0m\n"; \
		fi; \
		exit $$EXIT

# Build and run URI utility tests (with AddressSanitizer)
test-utils: $(LIB_OBJS)
	@mkdir -p $(TEST_BIN_DIR)
	$(CXX) $(CXX_FLAGS) -g3 -fsanitize=address,undefined $(INCLUDES) \
		$(LIB_SRCS) $(TEST_UTILS_SRC) -o $(TEST_UTILS_BIN)
	@echo "\n\033[1;33m>>> Running: URI Utility Tests (ASAN+UBSAN enabled) <<<\033[0m"
	@$(TEST_UTILS_BIN); \
		EXIT=$$?; \
		if [ $$EXIT -eq 0 ]; then \
			echo "\033[1;32m>>> test-utils PASSED <<<\033[0m\n"; \
		else \
			echo "\033[1;31m>>> test-utils FAILED (exit $$EXIT) <<<\033[0m\n"; \
		fi; \
		exit $$EXIT

# Build and run Response Serialization tests
test-response: $(LIB_OBJS)
	@mkdir -p $(TEST_BIN_DIR)
	$(CXX) $(CXX_FLAGS) -g3 -fsanitize=address,undefined $(INCLUDES) \
		$(LIB_SRCS) $(TEST_RESPONSE_SRC) -o $(TEST_RESPONSE_BIN)
	@echo "\n\033[1;33m>>> Running: Response Serialization Tests (ASAN+UBSAN enabled) <<<\033[0m"
	@$(TEST_RESPONSE_BIN); \
		EXIT=$$?; \
		if [ $$EXIT -eq 0 ]; then \
			echo "\033[1;32m>>> test-response PASSED <<<\033[0m\n"; \
		else \
			echo "\033[1;31m>>> test-response FAILED (exit $$EXIT) <<<\033[0m\n"; \
		fi; \
		exit $$EXIT

# Build and run Factory tests
test-factory: $(LIB_OBJS)
	@mkdir -p $(TEST_BIN_DIR)
	$(CXX) $(CXX_FLAGS) -g3 -fsanitize=address,undefined $(INCLUDES) \
		$(LIB_SRCS) $(TEST_FACTORY_SRC) -o $(TEST_FACTORY_BIN)
	@echo "\n\033[1;33m>>> Running: Response Factory Tests (ASAN+UBSAN enabled) <<<\033[0m"
	@$(TEST_FACTORY_BIN); \
		EXIT=$$?; \
		if [ $$EXIT -eq 0 ]; then \
			echo "\033[1;32m>>> test-factory PASSED <<<\033[0m\n"; \
		else \
			echo "\033[1;31m>>> test-factory FAILED (exit $$EXIT) <<<\033[0m\n"; \
		fi; \
		exit $$EXIT

# Build and run Mock Connection tests
test-mock: $(LIB_OBJS)
	@mkdir -p $(TEST_BIN_DIR)
	$(CXX) $(CXX_FLAGS) -g3 -fsanitize=address,undefined $(INCLUDES) \
		$(LIB_SRCS) $(TEST_MOCK_SRC) -o $(TEST_MOCK_BIN)
	@echo "\n\033[1;33m>>> Running: Mock Connection Tests (ASAN+UBSAN enabled) <<<\033[0m"
	@$(TEST_MOCK_BIN); \
		EXIT=$$?; \
		if [ $$EXIT -eq 0 ]; then \
			echo "\033[1;32m>>> test-mock PASSED <<<\033[0m\n"; \
		else \
			echo "\033[1;31m>>> test-mock FAILED (exit $$EXIT) <<<\033[0m\n"; \
		fi; \
		exit $$EXIT

# Run ALL tests (both suites); fails if any suite fails
test-all: test-request test-utils test-response test-factory test-mock
	@echo "\033[1;32m>>> All test suites passed! <<<\033[0m"

# Alias: 'make tests' runs everything
tests: test-all

# ---------------------------------------------------------------------------
# Standard targets
# ---------------------------------------------------------------------------

all: $(NAME)

clean:
	rm -rf $(OBJS_DIR) $(TEST_BIN_DIR)

fclean: clean
	rm -rf $(NAME)

re: fclean all

g: CXX_FLAGS += -g3
g: fclean
g: all

asan: CXX_FLAGS += -g3 -fsanitize=address
asan: fclean
asan: all

.PHONY: all clean fclean re g asan \
        test-request test-utils test-response test-factory test-mock test-all tests
