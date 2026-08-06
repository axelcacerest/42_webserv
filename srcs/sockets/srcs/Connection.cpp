#include "Connection.hpp"

#include <cstddef>

#include "EventLoop.hpp"
#include "ResponseFactory.hpp"
#include "Router.hpp"
#include "SessionManager.hpp"
#include "StatusCodes.hpp"
#include "utils.hpp"

bool Connection::handleRequest(void) {
    char    buffer[RECV_CHUNK];
    ssize_t bytes_read = ::recv(_fd, buffer, sizeof(buffer), 0);

    if (bytes_read == -1) {
        return (false);
    }

    if (bytes_read == 0) {
        _read_closed = true;
        if (!isRequestCompleted()) {
            return (false);
        }
        return (true);
    }

    bool was_complete = isRequestCompleted();
    _req.feed(std::string(buffer, bytes_read), _config);

    if (!was_complete && isRequestCompleted() && _cgi_active == false) {
        processReadyRequest();
    }

    return (true);
}

std::string Connection::resolveDocRoot(const HandlerResult &res) const {
    std::string docRoot;

    if (res.location && !res.location->getLocRootDir().empty()) {
        docRoot = res.location->getLocRootDir();
    } else {
        docRoot = _config->getRootDir();
    }
    if (docRoot.empty()) {
        docRoot = "./";
    }
    return (docRoot);
}

void Connection::startCgi(const HandlerResult &res) {
    if (res.cgi_interpreter.empty()) {
        buildError(STATUS_INTERNAL_SERVER_ERROR);
        return;
    }

    std::map<std::string, std::string> env = CgiHandler::buildCgiEnv(
        _req.getMethod(), res.path_info, res.filesystem_path,
        _req.getQueryString(), _req.getHeaders(), _req.getBody().length(),
        (!_config->getNames().empty() ? _config->getNames()[0] : ""),
        _config->getListen(), _client_ip, res.script_uri, resolveDocRoot(res),
        _req.getVersion());
    long timeout = (res.location && res.location->hasCGITimeout())
                       ? res.location->getCGITimeout()
                       : _config->getCGITimeout();

    std::vector<int> inherited;
    if (_loop != NULL) {
        _loop->collectOpenFds(inherited);
    }

    if (_cgi.start(res.filesystem_path, res.cgi_interpreter, env, timeout,
                   inherited) == false) {
        buildError(STATUS_INTERNAL_SERVER_ERROR);
        return;
    }
    _registered_fds.push_back(getCgiReadFd());
    _registered_fds.push_back(getCgiWriteFd());
    _cgi_active  = true;
    _new_cgi_fds = true;
}

std::string Connection::getHostName(void) const {
    std::string host  = _req.getHeader("Host");
    size_t      colon = host.find(':');

    if (colon != std::string::npos) host.erase(colon);

    HttpUtils::toLowerStr(host);
    return host;
}

bool Connection::hasServerName(const Server      *server,
                               const std::string &host) const {
    const std::vector<std::string> &names = server->getNames();

    for (size_t i = 0; i < names.size(); ++i) {
        if (names[i] == host) return true;
    }
    return false;
}

void Connection::selectVirtualHost(void) {
    if (_configs == NULL) return;

    std::string host = getHostName();

    for (size_t i = 0; i < _configs->size(); ++i) {
        const Server *server = _configs->at(i);

        if (hasServerName(server, host)) {
            _config = server;
            return;
        }
    }
}

void Connection::processReadyRequest() {
    if (_req.getState() == STATE_ERROR) {
        buildError(_req.getStatusCode());
        _res.setHeader("Connection", "close");
        return;
    }
    selectVirtualHost();

    HandlerResult res = Router::route(_req, *_config);

    if (res.type != HandlerResult::ERROR_PAGE && res.location &&
        res.location->getSessionEnabled()) {
        std::string sessionId = _req.getCookie("session_id");
        if (!SessionManager::getInstance().isValidSession(sessionId)) {
            sessionId = SessionManager::getInstance().createSession();
            if (!sessionId.empty()) {
                _new_session_cookie =
                    "session_id=" + sessionId +
                    "; Path=/; HttpOnly; SameSite=Strict; Max-Age=3600";
            }
        }
    }

    if (res.type == HandlerResult::CGI_EXECUTE) {
        startCgi(res);
    } else if (res.type == HandlerResult::STATIC_FILE) {
        _res = ResponseFactory::buildFileResponse(res.filesystem_path);
    } else if (res.type == HandlerResult::DIRECTORY_LISTING) {
        _res = ResponseFactory::buildDirectoryListingResponse(
            res.filesystem_path, _req.getPath());
    } else if (res.type == HandlerResult::REDIRECT) {
        _res = ResponseFactory::buildRedirectResponse(res.redirect_code,
                                                      res.redirect_url);
    } else if (res.type == HandlerResult::FILE_UPLOAD) {
        _res = ResponseFactory::buildUploadResponse(
            res.filesystem_path, _req.getBody(), res.created_uri);
    } else if (res.type == HandlerResult::FILE_DELETE) {
        _res = ResponseFactory::buildDeleteResponse(res.filesystem_path);
    } else {
        buildError(res.error_code ? res.error_code
                                  : STATUS_INTERNAL_SERVER_ERROR);
    }
    if (res.error_code == STATUS_METHOD_NOT_ALLOWED && res.location) {
        std::vector<std::string> methods = res.location->getMethods();
        std::string              allowed = "";
        for (size_t i = 0; i < methods.size(); i++) {
            allowed += methods[i] + (i != methods.size() - 1 ? ", " : "");
        }
        _res.setHeader("Allow", allowed);
    }
    if (_req.getHeader("Connection") == "close") {
        _res.setHeader("Connection", "close");
    }
}

bool Connection::handleResponse(void) {
    if (_write_offset == 0 && _write_buff.empty()) {
        if (!_new_session_cookie.empty()) {
            _res.addSetCookie(_new_session_cookie);
            _new_session_cookie.clear();
        } else {
            std::string sessionId = _req.getCookie("session_id");
            if (!sessionId.empty()) {
                SessionManager::getInstance().isValidSession(sessionId);
            }
        }
        if (_req.getMethod() == "HEAD") {
            _write_buff = _res.serializeHeaders();
        } else {
            _res.takeSerialized(_write_buff);
        }
    }

    size_t remaining = _write_buff.size() - _write_offset;

    ssize_t bytes_sent =
        ::send(_fd, _write_buff.c_str() + _write_offset, remaining, 0);

    if (bytes_sent == -1) {
        return (false);
    }
    if (bytes_sent == 0) {
        return (false);
    }

    _write_offset += bytes_sent;
    return (true);
}

Connection::Connection(int fd, const struct sockaddr_in &peer_address,
                       const std::vector<Server *> *configs, EventLoop *loop)
    : _fd(fd),
      _write_offset(0),
      _cgi_active(false),
      _new_cgi_fds(false),
      _configs(configs),
      _last_activity(time(NULL)),
      _loop(loop),
      _read_closed(false),
      _client_ip(Utils::translateAddress(peer_address)) {
    if (_configs && !_configs->empty()) {
        _config = _configs->at(0);
    } else {
        _config = NULL;
    }

    _req.setMaxBodySize(_config->getMaxSize());
    _registered_fds.push_back(_fd);
    _new_session_cookie = "";
}

Connection::~Connection() {
    if (_fd != -1) {
        ::close(_fd);
        _fd = -1;
    }
}

int Connection::getFd() const {
    return (_fd);
}

size_t Connection::getWriteOffset(void) const {
    return (_write_offset);
}

bool Connection::isRequestStarted() const {
    return (_req.getState() != STATE_REQUEST_LINE || !_req.getMethod().empty());
}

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
    }
    if (_cgi_active == true && fd == getCgiReadFd()) {
        _cgi.onReadable();
        if (_cgi.getHasError() == true) {
            handleCgiError();
            return true;
        }
        if (_cgi.outputComplete() == true) {
            clearCgi();
            if (_cgi.isValidResponse() == true) {
                _cgi.buildResponse(_res);
            } else {
                buildError(STATUS_BAD_GATEWAY);
                _res.setHeader("Connection", "close");
            }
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
            bool was_complete = isRequestCompleted();
            _req.feed("", _config);
            if (!was_complete && isRequestCompleted() && _cgi_active == false) {
                processReadyRequest();
            }
            if (_read_closed && !isRequestCompleted() && !_cgi_active) {
                return false;
            }
            return true;
        }
        return true;
    }
    if (_cgi_active == true && fd == getCgiWriteFd()) {
        const std::string &body = _req.getBody();
        _cgi.onWritable(body);
        if (_cgi.isWriteComplete(body) == true) {
            _loop->unregisterFd(getCgiWriteFd());
            _cgi.closeStdin();
            _req.dropBody();
        }
    }
    return true;
}

int Connection::getCgiReadFd() const {
    return _cgi.getOutReadFd();
}

int Connection::getCgiWriteFd() const {
    return _cgi.getInWriteFd();
}

bool Connection::hasNewCgiFds() const {
    return _new_cgi_fds;
}

void Connection::clearNewCgiFds() {
    _new_cgi_fds = false;
}

const std::vector<int> &Connection::getRegisteredFds() const {
    return (_registered_fds);
}

bool Connection::isCgiActive() const {
    return (_cgi_active);
}

bool Connection::isCgiTimedOut(time_t now) const {
    return (_cgi.isTimedOut(now));
}

void Connection::handleCgiTimedOut() {
    clearCgi();
    buildError(STATUS_GATEWAY_TIMEOUT);
}

bool Connection::isIdleTimedOut(time_t now) const {
    return (now - _last_activity >= _config->getIdleTimeout());
}

void Connection::handleIdleTimedOut() {
    buildError(STATUS_REQUEST_TIMEOUT);
}

void Connection::reset() {
    _cgi.killCgi();
    _req.reset();
    _res.release();
    _res = HttpResponse();
    std::string().swap(_write_buff);
    _write_offset  = 0;
    _last_activity = time(NULL);
    _cgi_active    = false;
    _new_cgi_fds   = false;
    _cgi.reset();
    _req.setMaxBodySize(_config->getMaxSize());
    _registered_fds.clear();
    _registered_fds.push_back(_fd);
    _new_session_cookie.clear();
}

void Connection::forceKillCgi() {
    _cgi.killCgi();
}

void Connection::handleCgiError() {
    clearCgi();
    buildError(STATUS_BAD_GATEWAY);
}

bool Connection::getReadClosed() const {
    return (_read_closed);
}

void Connection::clearCgi() {
    _loop->unregisterFd(getCgiReadFd());
    _loop->unregisterFd(getCgiWriteFd());
    _cgi.killCgi();
    _cgi.closeStdout();
    _cgi.closeStdin();
    _cgi_active = false;
}

void Connection::buildError(int code) {
    std::string errPath = "";
    if (_config) {
        std::string customPage = _config->getErrorPage(code);
        if (!customPage.empty()) {
            if (customPage[0] == '/') {
                const Location *loc = _config->matchLocation(customPage);
                if (loc != NULL) {
                    errPath = Router::resolvePath(customPage, *loc, *_config);
                }
            } else {
                errPath = customPage;
            }
        }
        _res = ResponseFactory::buildErrorResponse(code, errPath);
    }
}
