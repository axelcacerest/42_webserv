#include "ListenSocket.hpp"

bool set_fcntl(int fd) {
    if (::fcntl(fd, F_SETFL, O_NONBLOCK) < 0)
        return (false);
    return (true);
}
