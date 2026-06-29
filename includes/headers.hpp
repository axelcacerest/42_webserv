#ifndef HEADERS_HPP
#define HEADERS_HPP

#include "webserv.hpp"

#include <fcntl.h>
#include <sys/time.h>

#include <iostream>
#include <ostream>

#include <cerrno>
#include <cstdlib>

#include <csignal>
#include <cstring>
#include <netdb.h>
#include <sys/epoll.h>
#include <sys/socket.h>

#include <map>
#include <set>
#include <sstream>
#include <sys/wait.h>
#include <vector>

// helpers

void test_response(int cp);
void print_addrinfo(const struct addrinfo *ai);
bool set_fcntl(int fd);
//

#endif
