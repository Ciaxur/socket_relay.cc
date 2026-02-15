#include "socket/socket.h"


bool SocketTCP::_accept(ClientSocket *csock) {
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

SocketTCP::SocketTCP() : Socket() {
  this->sock_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (sock_fd < 0) {
    error = strerror(errno);
    return;
  }
}

bool SocketTCP::init_server(const uint16_t port, const int backlog) {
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

bool SocketTCP::serve() {
  ClientSocket csock;
  if (!_accept(&csock)) {
    fmt::println("Failed to accept client connection: {}",
                 csock.get_error_str());
    return false;
  }

  const ConnectionInfo client_info = csock.get_connection_info();
  fmt::println("Connected client: {}:{}", client_info.address,
               client_info.port);

  // TODO: impl. polling a socket
  // TODO: maybe wrap IO into Socket class?
  // TEST:
  const char *msg = "hello\n";
  write(csock.sock_fd, &msg, strlen(msg));

  char buffer[255];
  ssize_t nbytes = read(csock.sock_fd, buffer, sizeof(buffer));
  fmt::println("read[{}B]: {}", nbytes, buffer);

  return true;
}


