#ifndef CONNECTION_HPP
#define CONNECTION_HPP

#include "headers.hpp"
#include "macros.hpp"
#include "Request.hpp"
#include "HttpResponse.hpp"

class Connection {
  public:
    Connection(int fd);
    ~Connection();

    int getFd() const;
    std::string getReadBuff() const;
    std::string getWriteBuff() const;
    size_t getWriteOffset() const;
    bool handleRequest(void);
    bool handleResponse(void);
	bool isRequestCompleted() const;

  private:
    Connection();
    Connection(Connection const &obj);
    Connection &operator=(Connection const &obj);
    int _fd;
    std::string _read_buff;
    std::string _write_buff;
    size_t _write_offset;
	Request _req;
	HttpResponse _res;
};

#endif
