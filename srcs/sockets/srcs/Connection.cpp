#include "Connection.hpp"
#include "ResponseFactory.hpp"
#include "Router.hpp"

bool Connection::handleRequest(void) {
    char buffer[RECV_CHUNK] = {0};
    int bytes_read = ::recv(_fd, buffer, sizeof(buffer), 0);

    if (bytes_read == -1) {
        std::cerr << "recv error" << std::endl;
        return (false);
    } else if (bytes_read == 0) {
        std::cout << "Client " << _fd << " disconnected." << std::endl;
        return (false);
    }

    _req.feed(std::string(buffer, bytes_read));

    if (_req.getState() == STATE_ERROR) {
        _res = ResponseFactory::buildErrorResponse(_req.getStatusCode());
    }

    if (_req.getState() == STATE_COMPLETE && _cgi_active == false) {
        Router router;
        HandlerResult res = router.route(_req, *_config);

        if (res.type == HandlerResult::CGI_EXECUTE) {
            std::string scriptPath = res.filesystem_path;
            std::map<std::string, std::string> env = CgiHandler::buildCgiEnv(
                _req.getMethod(), _req.getPath(), scriptPath,
                _req.getQueryString(), _req.getHeaders(),
                _req.getBody().length(), _config->_server_name,
                _config->_port, "127.0.0.1", scriptPath);
                // TODO: change 127.0.0.1 to actual client ip.
            _cgi_pipes = _cgi.start(scriptPath, CGI_PYTHON_PATH, env);
            if (_cgi_pipes.pid == -1) {
                _res = ResponseFactory::buildErrorResponse(500);
            } else {
                _registered_fds.push_back(getCgiReadFd());
                _registered_fds.push_back(getCgiWriteFd());
                _cgi_active = true;
                _new_cgi_fds = true;
            }
        } else if (res.type == HandlerResult::STATIC_FILE) {
            _res = ResponseFactory::buildFileResponse(res.filesystem_path);
        } else if (res.type == HandlerResult::DIRECTORY_LISTING) {
            _res = ResponseFactory::buildDirectoryListingResponse(
                res.filesystem_path, _req.getPath());
        } else if (res.type == HandlerResult::REDIRECT) {
            _res = ResponseFactory::buildRedirectResponse(res.redirect_code,
                                                          res.redirect_url);
        } else if (res.type == HandlerResult::FILE_UPLOAD) {
            _res = ResponseFactory::buildUploadResponse(res.filesystem_path,
                                                            _req.getBody());
        } else if (res.type == HandlerResult::FILE_DELETE) {
            _res = ResponseFactory::buildDeleteResponse(res.filesystem_path);
        } else {
            _res = ResponseFactory::buildErrorResponse(
                res.error_code ? res.error_code : 500);
        }
        if (_req.getHeader("Connection") == "close") {
            _res.setHeader("Connection", "close");
        }
    }

    return (true);
}

bool Connection::handleResponse(void) {
    if (_write_offset == 0 && _write_buff.empty()) {
        _write_buff = _res.serialize();
    }

    size_t remaining = _write_buff.size() - _write_offset;
    size_t to_send = remaining < SEND_CHUNK ? remaining : SEND_CHUNK;

    int bytes_sent =
        ::send(_fd, _write_buff.c_str() + _write_offset, to_send, 0);

    if (bytes_sent == -1) {
        std::cerr << "send error" << std::endl;
        return (false);
    } else if (bytes_sent == 0) {
        return (false);
    }

    _write_offset += bytes_sent;
    return (true);
}

Connection::Connection(int fd, ServerBlock const *config)
    : _fd(fd), _write_offset(0), _cgi_active(false), _new_cgi_fds(false),
      _config(config), _last_activity(time(NULL)) {
    _registered_fds.push_back(_fd);
}

Connection::~Connection() {}

int Connection::getFd() const { return (_fd); }

std::string Connection::getReadBuff(void) const { return (_read_buff); }

std::string Connection::getWriteBuff(void) const { return (_write_buff); }

size_t Connection::getWriteOffset(void) const { return (_write_offset); }

bool Connection::isRequestCompleted() const {
    return (_req.getState() == STATE_COMPLETE ||
            _req.getState() == STATE_ERROR);
}

bool Connection::isResponseReady() const {
    if (_cgi_active) {
        return _cgi.outputComplete();
    }
    return isRequestCompleted();
}

bool Connection::handleRead(int fd) {
    _last_activity = time(NULL);
    
    if (fd == _fd) {
        return handleRequest();
    } else if (_cgi_active && fd == _cgi_pipes.outRead) {
        _cgi.onReadable();
        if (_cgi.getHasError()) {
            _cgi.reap(false);
            _cgi.closeStdout();
            _cgi_pipes.outRead = -1;
            _cgi_active = false;
            _res = ResponseFactory::buildErrorResponse(502);
            return true;
        }
        if (_cgi.outputComplete() == true) {
            _cgi.reap(false);
            _res = _cgi.buildResponse();
            _cgi.closeStdout();
            _cgi_pipes.outRead = -1;
            _cgi_active = false;
        }
    }
    return true;
}

bool Connection::handleWrite(int fd) {
    _last_activity = time(NULL);
    if (fd == _fd) {
        if (handleResponse() == false) {
            return false;
        }
        if (_write_offset >= _write_buff.size()) {
            if (_req.getHeader("Connection") == "close" ||
                _res.getHeader("Connection") == "close") {
                    return false;
                }
            reset();
            return true;
        }
        return true;
    } else if (_cgi_active && fd == _cgi_pipes.inWrite) {
        const std::string &body = _req.getBody();
        _cgi.onWritable(body);
        if (_cgi.isWriteComplete(body)) {
            _cgi.closeStdin();
            _cgi_pipes.inWrite = -1;
        }
    }
    return true;
}

int Connection::getCgiReadFd() const { return _cgi_pipes.outRead; }

int Connection::getCgiWriteFd() const { return _cgi_pipes.inWrite; }

bool Connection::hasNewCgiFds() const { return _new_cgi_fds; }

void Connection::clearNewCgiFds() { _new_cgi_fds = false; }

const std::vector<int> &Connection::getRegisteredFds() const {
    return (_registered_fds);
}

pid_t Connection::getCgiPid() const { return (_cgi.getPid()); }

bool Connection::isCgiActive() const { return (_cgi_active); }

bool Connection::isCgiTimedOut(time_t now) const {
    return (_cgi.isTimedOut(now));
}

void Connection::handleCgiTimedOut() {
    _cgi.reap(true);
    _cgi.closeStdin();
    _cgi.closeStdout();
    _cgi_pipes.inWrite = -1;
    _cgi_pipes.outRead = -1;
    _cgi_active = false;
    _res = ResponseFactory::buildErrorResponse(STATUS_CODE_SERVER_TIMEOUT);
}

bool Connection::isIdleTimedOut(time_t now) const {
    return (now - _last_activity > 30);
}

void Connection::handleIdleTimedOut() {
    if (!isRequestCompleted()) {
        _res = ResponseFactory::buildErrorResponse(408);
    }
}

void Connection::reset() {
    _req.reset();
    _res = HttpResponse();
    _write_buff.clear();
    _write_offset = 0;
    _last_activity = time(NULL);
}