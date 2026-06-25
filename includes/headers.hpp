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
#include <netdb.h>
#include <cstring>
#include <sys/epoll.h>
#include <sys/socket.h>

#include <map>
#include <set>

// helpers

void test_response(int cp);
void print_addrinfo(const struct addrinfo *ai);
bool set_fcntl(int fd);
//

#endif
