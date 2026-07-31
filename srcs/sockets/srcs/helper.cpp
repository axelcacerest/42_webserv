#include "ListenSocket.hpp"

bool set_fcntl(int fd) {
    if (::fcntl(fd, F_SETFL, O_NONBLOCK) < 0)
        return (false);
    if (::fcntl(fd, F_SETFD, FD_CLOEXEC) < 0)
        return (false);
    return (true);
}
