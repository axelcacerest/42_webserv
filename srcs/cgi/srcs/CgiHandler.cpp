#include "CgiHandler.hpp"
#include "StatusCodes.hpp"
#include "HttpUtils.hpp"
#include "utils.hpp"
#include <sstream>
#include <unistd.h>
#include <stdexcept>
#include <dirent.h>

CgiHandler::CgiHandler()
    : _pid(-1), _in_write(-1), _out_read(-1), _output(""), _body_offset(0),
      _eof(false), _error(false), _start(time(NULL)), _timeout(CGI_TIMEOUT_S) {}

CgiHandler::~CgiHandler() {
	closeStdin();
	closeStdout();
}

void CgiHandler::reset() {
    _pid = -1;
    _in_write = -1;
    _out_read = -1;
    std::string().swap(_output);
    _body_offset = 0;
    _eof = false;
    _error = false;
    _start = time(NULL);
    _timeout = CGI_TIMEOUT_S;
}

static void cgi_child_fail(const char *msg) {
    size_t len = 0;
    while (msg[len])
        ++len;
    ssize_t ret = ::write(STDERR_FILENO, msg, len);
    (void)ret;
    ::_exit(1);
}

static void cgi_execve(std::string const &pathname,
                       std::vector<std::string> const &argv,
                       std::map<std::string, std::string> const &env) {

    std::vector<std::string> env_strings;
    std::map<std::string, std::string>::const_iterator it;
    std::vector<char *> c_env;
    std::vector<char *> c_argv;

    for (it = env.begin(); it != env.end(); ++it) {
        env_strings.push_back(it->first + "=" + it->second);
    }

    for (size_t i = 0; i < env_strings.size(); ++i) {
        c_env.push_back(const_cast<char *>(env_strings[i].c_str()));
    }
    c_env.push_back(NULL);

    for (size_t i = 0; i < argv.size(); ++i) {
        c_argv.push_back(const_cast<char *>(argv[i].c_str()));
    }
    c_argv.push_back(NULL);

    ::execve(pathname.c_str(), &c_argv[0], &c_env[0]);
}

static void close_pipe(int *pipe) {
    if (pipe[0] != -1)
        ::close(pipe[0]);
    if (pipe[1] != -1)
        ::close(pipe[1]);
}

static bool split_cgi_headers(const std::string &output, std::string &headers, std::string &body) {
    size_t pos = output.find("\r\n\r\n");
    size_t sepLen = 4;
    if (pos == std::string::npos) {
        pos = output.find("\n\n");
        sepLen = 2;
    }
    if (pos == std::string::npos)
        return false;
    headers = output.substr(0, pos);
    body = output.substr(pos + sepLen);
    return true;
}

bool CgiHandler::start(const std::string &scriptPath,
                       const std::string &interp,
                       std::map<std::string, std::string> &env,
                       long timeout) {
    _timeout = timeout;
    int pipeIn[2];
    int pipeOut[2];

    if (::pipe(pipeIn) == -1) {
        return false;
    }
    ::fcntl(pipeIn[0], F_SETFD, FD_CLOEXEC);
    ::fcntl(pipeIn[1], F_SETFD, FD_CLOEXEC);

    if (::pipe(pipeOut) == -1) {
        close_pipe(pipeIn);
        return false;
    }
    ::fcntl(pipeOut[0], F_SETFD, FD_CLOEXEC);
    ::fcntl(pipeOut[1], F_SETFD, FD_CLOEXEC);

    _pid = ::fork();

    if (_pid == -1) {
        close_pipe(pipeIn);
        close_pipe(pipeOut);
        return false;
    }

    if (_pid == 0) {
        std::vector<std::string> av;
        av.push_back(interp);
        av.push_back(scriptPath);

        std::string method = env["REQUEST_METHOD"];
        std::string query = env["QUERY_STRING"];

        if (method == "GET" && query.find("=") == std::string::npos)
        {
            std::stringstream ss(query);
            std::string word;
            while (std::getline(ss, word, '+'))
            {
                av.push_back(decodePercent(word));
            }
        }

        ::close(pipeIn[STDOUT_FILENO]);
        ::close(pipeOut[STDIN_FILENO]);

        ::dup2(pipeIn[STDIN_FILENO], STDIN_FILENO);
        ::dup2(pipeOut[STDOUT_FILENO], STDOUT_FILENO);

        ::close(pipeIn[STDIN_FILENO]);
        ::close(pipeOut[STDOUT_FILENO]);

        DIR *dir = ::opendir("/proc/self/fd");
        if (dir != NULL) {
            std::vector<int> fds_to_close;
            struct dirent *ent;
            while ((ent = ::readdir(dir)) != NULL) {
                if (ent->d_name[0] == '.')
                    continue;
                int fd = 0;
                if (Utils::safeStrToInt(ent->d_name, fd) && fd > 2) {
                    fds_to_close.push_back(fd);
                }
            }
            ::closedir(dir);
            for (size_t i = 0; i < fds_to_close.size(); ++i) {
                ::close(fds_to_close[i]);
            }
        } else {
            for (int fd = 3; fd < 4096; ++fd) {
                ::close(fd);
            }
        }

        size_t lastSlashPath = scriptPath.find_last_of('/');
        if (lastSlashPath != std::string::npos) {
            std::string rawScriptPath;
            if (lastSlashPath == 0) {
                rawScriptPath = "/";
            } else {
                rawScriptPath = scriptPath.substr(0, lastSlashPath);
            }
            if (chdir(rawScriptPath.c_str()) == -1) {
                cgi_child_fail("webserv: CGI chdir failed\n");
            }
        }

        cgi_execve(interp, av, env);
        cgi_child_fail("webserv: CGI exec failed\n");
    } else {
        ::close(pipeIn[STDIN_FILENO]);
        ::close(pipeOut[STDOUT_FILENO]);

        _in_write = pipeIn[STDOUT_FILENO];
        _out_read = pipeOut[STDIN_FILENO];

        _start = time(NULL);

        if (::fcntl(_in_write, F_SETFL, O_NONBLOCK) == -1 ||
            ::fcntl(_out_read, F_SETFL, O_NONBLOCK) == -1) {
            closeStdin();
            closeStdout();
            ::kill(_pid, SIGKILL);
            ::waitpid(_pid, NULL, WNOHANG);
            _pid = -1;
            return false;
        }
    }
    return true;
}

void CgiHandler::onWritable(const std::string &body) {
    if (_in_write == -1)
        return;
    if (_body_offset < body.length()) {
        size_t remaining = body.length() - _body_offset;
        size_t to_write =
            remaining > CGI_CHUNK_SIZE ? CGI_CHUNK_SIZE : remaining;
        int w = ::write(_in_write, &body[_body_offset], to_write);
        if (w > 0) {
            _body_offset += w;
        } else if (w == 0 || w == -1) {
            closeStdin();
        }
    }
}

void CgiHandler::onReadable() {
    char buff[CGI_CHUNK_SIZE];

    if (_out_read == -1)
        return;

    int r = ::read(_out_read, buff, CGI_CHUNK_SIZE);
    if (r > 0) {
        if (_output.size() + static_cast<size_t>(r) > MAX_CGI_OUTPUT) {
            _error = true;
            return;
        }
        _output.append(buff, r);
    } else if (r == 0) {
        _eof = true;
    } else if (r == -1) {
        _error = true;
    }
}

void CgiHandler::closeStdin() {
    if (_in_write != -1) {
        ::close(_in_write);
        _in_write = -1;
    }
}

void CgiHandler::closeStdout() {
    if (_out_read != -1) {
        ::close(_out_read);
        _out_read = -1;
    }
}

bool CgiHandler::outputComplete() const { return _eof; }

void CgiHandler::killCgi() {
    if (_pid == -1)
        return;
    if (::waitpid(_pid, NULL, WNOHANG) == 0)
        ::kill(_pid, SIGKILL);
    _pid = -1;
}

HttpResponse CgiHandler::buildResponse() const {
    HttpResponse response;
    response.setStatus(STATUS_OK);

    if (_output.empty()) {
        response.setStatus(STATUS_BAD_GATEWAY);
        return response;
    }

    std::string headerPart = "";
    std::string bodyPart = "";

    if (!split_cgi_headers(_output, headerPart, bodyPart)) {
        response.setStatus(STATUS_BAD_GATEWAY);
		response.setHeader("Connection", "close");
        return response;
    }

    response.setBody(bodyPart);

    size_t start = 0;
    bool hasStatus = false;
    bool hasLocation = false;

    while (start < headerPart.length()) {
        size_t end = headerPart.find('\n', start);
        if (end == std::string::npos) {
            end = headerPart.length();
        }

        std::string line = headerPart.substr(start, end - start);
        if (line.empty() == false && line[line.length() - 1] == '\r') {
            line.erase(line.length() - 1);
        }

        size_t colon = line.find(':');
        if (colon != std::string::npos) {
            std::string key = line.substr(0, colon);
            std::string value = line.substr(colon + 1);

            size_t first = value.find_first_not_of(" \t");
            if (first != std::string::npos) {
                value = value.substr(first);
            } else {
                value = "";
            }

            std::string lowerKey = key;
            HttpUtils::toLowerStr(lowerKey);
            if (lowerKey == "status") {
                int code = 0;
                if (Utils::safeStrToInt(value, code, 10, true) && code >= 100 && code <= 599) {
                    response.setStatus(code);
                    hasStatus = true;
                } else {
                    response.setStatus(STATUS_INTERNAL_SERVER_ERROR);
                }
            } else if (lowerKey == "set-cookie") {
				response.addSetCookie(value);
			} else {
                response.setHeader(key, value);
            }
            if (lowerKey == "location") {
                hasLocation = true;
            }
        }

        start = end + 1;
    }

    if (hasLocation && !hasStatus) {
        response.setStatus(STATUS_FOUND);
    }

    return response;
}

bool CgiHandler::isTimedOut(time_t now) const {
    return (now - _start) >= _timeout;
}

bool CgiHandler::isWriteComplete(const std::string &body) const {
    return _body_offset >= body.length();
}

std::map<std::string, std::string> CgiHandler::buildCgiEnv(
    const std::string &method, const std::string &pathInfo,
    const std::string &scriptPath, const std::string &queryString,
    const std::map<std::string, std::string> &requestHeaders,
    size_t contentLength, const std::string& serverName, int serverPort,
    const std::string& clientIp,
    const std::string& scriptUri, const std::string& documentRoot,
	const std::string& httpVersion) {
    std::map<std::string, std::string> env;
    std::map<std::string, std::string>::const_iterator it;

    env["REQUEST_METHOD"] = method;

    // No RFC compliant, this solution works with the 42 intranet webserv tester
    env["PATH_INFO"] = pathInfo.empty() ? scriptUri : pathInfo;

    env["SCRIPT_NAME"] = scriptUri;
    env["SCRIPT_FILENAME"] = scriptPath;
    env["QUERY_STRING"] = queryString;

    if (contentLength > 0) {
        std::stringstream ss;
        ss << contentLength;
        env["CONTENT_LENGTH"] = ss.str();
    }

    env["SERVER_PROTOCOL"] = httpVersion;
    env["SERVER_SOFTWARE"] = SERVER_SOFTWARE_VERSION;
    env["GATEWAY_INTERFACE"] = CGI_VERSION;
    env["REDIRECT_STATUS"] = CGI_REDIRECT_STATUS;

    env["SERVER_NAME"] = serverName;
    env["REMOTE_ADDR"] = clientIp;
    std::string cleanDocRoot = documentRoot;
    if (cleanDocRoot.length() > 1 && cleanDocRoot[cleanDocRoot.length() - 1] == '/') {
        cleanDocRoot = cleanDocRoot.substr(0, cleanDocRoot.length() - 1);
    }

    if (!pathInfo.empty()) {
        std::string cleanPathInfo = pathInfo;
        if (cleanPathInfo[0] != '/') {
            cleanPathInfo = "/" + cleanPathInfo;
        }
        env["PATH_TRANSLATED"] = cleanDocRoot + cleanPathInfo;
    }

    env["DOCUMENT_ROOT"] = cleanDocRoot;
    env["SERVER_ADMIN"] = "admin@localhost";

    std::string rawUri = scriptUri;
    if (!pathInfo.empty()) {
        rawUri += pathInfo;
    }
    if (!queryString.empty()) {
        rawUri += "?" + queryString;
    }
    env["REQUEST_URI"] = rawUri;

    std::stringstream ss_port;
    ss_port << serverPort;
    env["SERVER_PORT"] = ss_port.str();

    for (it = requestHeaders.begin(); it != requestHeaders.end(); ++it) {
        std::string key = it->first;
        for (size_t i = 0; i < key.length(); ++i) {
            if (key[i] == '-')
                key[i] = '_';
            else
                key[i] = std::toupper(key[i]);
        }
        if (key != "CONTENT_LENGTH" && key != "CONTENT_TYPE")
            env["HTTP_" + key] = it->second;
        else if (key == "CONTENT_TYPE")
            env["CONTENT_TYPE"] = it->second;
    }

    return env;
}

pid_t CgiHandler::getPid() const {
	return (_pid);
}

bool CgiHandler::getHasError() const {
    return _error;
}

int CgiHandler::getInWriteFd() const {
    return _in_write;
}

int CgiHandler::getOutReadFd() const {
    return _out_read;
}

bool CgiHandler::isValidResponse() const
{
    std::string headerPart = "";
    std::string bodyPart = "";

    if (_output.empty() || !split_cgi_headers(_output, headerPart, bodyPart))
        return false;
    size_t start = 0;
    while (start <= headerPart.length()) {
        size_t end = headerPart.find('\n', start);
        if (end == std::string::npos)
            end = headerPart.length();
        std::string line = headerPart.substr(start, end - start);
        if (!line.empty() && line[line.length() - 1] == '\r')
            line.erase(line.length() - 1);
        size_t colon = line.find(':');
        if (colon != std::string::npos && colon > 0 &&
            line.find_first_of(" \t") > colon) {
            return true;
        }
        start = end + 1;
    }
    return false;
}