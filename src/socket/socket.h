#pragma once
#include <cassert>
#include <cstdint>
#include <fmt/base.h>
#include <fmt/format.h>
#include <string>
#include <string_view>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#include <arpa/inet.h>

class SocketTCP;

struct ConnectionInfo {
public:
  std::string address;
  uint16_t port;

  static ConnectionInfo parse_from(const sockaddr_in &sin) {
    return {
        .address = inet_ntoa(sin.sin_addr),
        .port = ntohs(sin.sin_port),
    };
  }
};

class Socket {
protected:
  int sock_fd;
  sockaddr_in sock_info;
  std::string error;

public:
  Socket();
  Socket(int sock_fd);
  ~Socket();

  std::string_view get_error_str();
  ConnectionInfo get_connection_info();

  bool is_valid_sock();
  bool set_socket_option(int level, int opt_name, const int opt_val);

  friend SocketTCP;
};


class ClientSocket : public Socket {
public:
  ClientSocket(int sock_fd, sockaddr_in sock_info);
  ClientSocket() = default;
  ~ClientSocket() = default;
};


class SocketTCP: public Socket {
  public:
    uint16_t port;

  private:
    bool _accept(ClientSocket *csock);

  public:
    SocketTCP();
    ~SocketTCP() = default;

    bool init_server(const uint16_t port, const int backlog);
    bool serve();
};

