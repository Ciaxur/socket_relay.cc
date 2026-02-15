#include <asm-generic/socket.h>
#include <cassert>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <fmt/base.h>
#include <fmt/format.h>
#include <string>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#include <arpa/inet.h>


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

int accept_clients(int sock_fd) {
  sockaddr_in client;
  socklen_t client_len = sizeof(client);

  int client_sock = accept(sock_fd, reinterpret_cast<sockaddr *>(&client), &client_len);
  if (client_sock < 0) {
    const char *err = strerror(errno);
    fmt::println("Failed to accept client connection: {}", err);
    return 1;
  }

  const ConnectionInfo client_info = ConnectionInfo::parse_from(client);
  fmt::println("Connected client: {}:{}", client_info.address,
               client_info.port);

  // TEST:
  const char* msg = "hello\n";
  write(client_sock, &msg, strlen(msg));


  char buffer[255];
  ssize_t nbytes = read(client_sock, buffer, sizeof(buffer));
  fmt::println("read[{}B]: {}", nbytes, buffer);

  close(client_sock);
  return 0;
}


int main() {
  int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (sock_fd < 0) {
    const char *err = strerror(errno);
    fmt::println("Failed to create socket: {}", err);
    return 1;
  }

  int opt = 1;
  if (setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
    const char *err = strerror(errno);
    fmt::println("Failed to set socket option: {}", err);
    return 1;
  }

  const uint16_t port = 6969;
  sockaddr_in addr = {0};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  addr.sin_addr.s_addr = INADDR_ANY;

  if (bind(sock_fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0) {
    const char *err = strerror(errno);
    fmt::println("Failed to bind socket: {}", err);
    return 1;
  }


  if (listen(sock_fd, 10) < 0) {
    const char *err = strerror(errno);
    fmt::println("Failed to listen on socket: {}", err);
    return 1;
  }

  fmt::println("Listening on ::{}", port);

  // TODO:
  fmt::println("accept_clients -> {}", accept_clients(sock_fd));

  if (sock_fd != -1 && close(sock_fd) < 0) {
    const char *err = strerror(errno);
    fmt::println("Failed to close socket: {}", err);
    return 1;
  }

  return 0;
};
