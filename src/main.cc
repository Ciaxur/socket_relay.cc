#include <asm-generic/socket.h>
#include <cassert>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <fmt/base.h>
#include <fmt/format.h>
#include <string>
#include <string_view>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#include <arpa/inet.h>

#define TODO(s) assert(0 && "TODO: " s)
#define IMPLEMENT(s) assert(0 && "IMPLEMENT: " s)

class SocketTCP;

struct ConnectionInfo {
  public:
    std::string address;
    uint16_t port;

    static ConnectionInfo parse_from(const sockaddr_in& sin) {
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
  Socket() : sock_fd(-1), sock_info({0}) {}
  Socket(int sock_fd) : sock_fd(sock_fd), sock_info({0}) {}
  ~Socket() {
    if (is_valid_sock() && close(sock_fd) < 0) {
      const char *err = strerror(errno);
      fmt::println("Failed to close socket: {}", err);
    }
  }

  std::string_view get_error_str() { return error; }

  ConnectionInfo get_connection_info() {
    return ConnectionInfo::parse_from(sock_info);
  }

  bool is_valid_sock() { return sock_fd > -1; }

  bool set_socket_option(int level, int opt_name, const int opt_val) {
    if (!is_valid_sock()) {
      error = "Invalid socket descriptor";
      return false;
    }

    if (setsockopt(sock_fd, level, opt_name, &opt_val, sizeof(opt_val)) < 0) {
      error = strerror(errno);
      return false;
    }
    return true;
  }

  friend SocketTCP;
};

class ClientSocket : public Socket {
public:
  ClientSocket(int sock_fd, sockaddr_in sock_info) : Socket(sock_fd) {
    this->sock_info = sock_info;
  }
  ClientSocket() = default;
  ~ClientSocket() = default;
};


class SocketTCP: public Socket {
  public:
    uint16_t port;

  private:
    bool _accept(ClientSocket *csock) {
      socklen_t client_len = sizeof(csock->sock_info);

      csock->sock_fd =
          accept(sock_fd, reinterpret_cast<sockaddr *>(&csock->sock_info),
                 &client_len);
      if (csock->sock_fd < 0) {
        error = strerror(errno);
        return false;
      }

      return true;
    }

  public:
    SocketTCP() : Socket() {
      this->sock_fd = socket(AF_INET, SOCK_STREAM, 0);
      if (sock_fd < 0) {
        error = strerror(errno);
        return;
      }
    }
    ~SocketTCP() = default;

    bool init_server(const uint16_t port, const int backlog) {
      this->port = port;

      sockaddr_in addr = {0};
      addr.sin_family = AF_INET;
      addr.sin_port = htons(port);
      addr.sin_addr.s_addr = INADDR_ANY;

      if (bind(sock_fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) <
          0) {
        error = strerror(errno);
        return false;
      }
      sock_info = addr;

      if (listen(sock_fd, backlog) < 0) {
        error = strerror(errno);
        return false;
      }

      return true;
    }

    bool serve() {
      ClientSocket csock;
      if (!_accept(&csock)) {
        fmt::println("Failed to accept client connection: {}",
                     csock.get_error_str());
        return false;
      }

      const ConnectionInfo client_info = csock.get_connection_info();
      fmt::println("Connected client: {}:{}", client_info.address,
                   client_info.port);

      // TODO: maybe wrap IO into Socket class?
      // TEST:
      const char *msg = "hello\n";
      write(csock.sock_fd, &msg, strlen(msg));

      char buffer[255];
      ssize_t nbytes = read(csock.sock_fd, buffer, sizeof(buffer));
      fmt::println("read[{}B]: {}", nbytes, buffer);

      return true;
    }
};


int main() {
  SocketTCP srv;
  if (!srv.is_valid_sock()) {
    fmt::println("Failed to create tcp socket: {}", srv.get_error_str());
    return 1;
  }

  if (!srv.set_socket_option(SOL_SOCKET, SO_REUSEADDR, 1)) {
    fmt::println("Failed to set socket option: {}", srv.get_error_str());
    return 1;
  }

  if (!srv.init_server(6969, 10)) {
    fmt::println("Failed to bind socket to port {}: {}", srv.port,
                 srv.get_error_str());
    return 1;
  }

  fmt::println("Listening on ::{}", srv.port);
  if(!srv.serve()) {
    fmt::println("Failed to serve: {}", srv.get_error_str());
    return 1;
  }

  return 0;
};
