#pragma once
#include "buffer.h"
#include <cassert>
#include <cstdint>
#include <fmt/base.h>
#include <fmt/format.h>
#include <memory>
#include <string>
#include <string_view>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#include <arpa/inet.h>
#include <unordered_map>
#include <vector>

class RelayTCPServer;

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

struct SocketBuffer {
  std::vector<uint8_t> data;
  ssize_t bytes;

  void clear() {
    std::fill(data.begin(), data.end(), 0);
    bytes = 0;
  }
};


class Socket {
protected:
  int sock_fd;
  sockaddr_in sock_info;
  std::string error;
  ConnectionInfo parsed_sock_info;

  SocketBuffer read_buffer;
  CircularBuffer write_buffer;

private:
  void _init_buffers();

public:
  Socket();
  Socket(int sock_fd);
  ~Socket();

  std::string_view get_error_str();
  const ConnectionInfo &get_connection_info();
  const int get_sock_fd() const;

  bool is_valid_sock();
  bool set_socket_option(int level, int opt_name, const int opt_val);
  bool set_nonblocking();

  SocketBuffer& read();
  bool write(const uint8_t* chunk, size_t len);
  bool close();


  friend RelayTCPServer;
};


class ClientSocket : public Socket {
public:
  ClientSocket(int sock_fd, sockaddr_in sock_info);
  ClientSocket() = default;
  ~ClientSocket() = default;

  bool connect(const std::string& host, const uint16_t port);
  bool init_tcp_sock();
  uint64_t get_id();
};


class RelayTCPServer: public Socket {
  public:
    uint16_t port;

  private:
    std::unordered_map<uint64_t, std::shared_ptr<ClientSocket>> client_connections;
    std::unique_ptr<ClientSocket> upstream_client;

    bool _accept(ClientSocket *csock);

  public:
    RelayTCPServer();
    ~RelayTCPServer() = default;

    bool init_server(const uint16_t port, const int backlog);
    bool init_relay_client(const std::string& host, const uint16_t port);
    bool serve();
};

