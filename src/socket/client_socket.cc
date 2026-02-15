#include "socket/socket.h"
#include <cassert>
#include <cstdint>
#include <cstring>
#include <fmt/format.h>
#include <sys/socket.h>

ClientSocket::ClientSocket(int sock_fd, sockaddr_in sock_info)
    : Socket(sock_fd) {
  this->sock_info = sock_info;
}

uint64_t ClientSocket::get_id() {
  assert(is_valid_sock());
  const ConnectionInfo& info = get_connection_info();

  uint64_t id = 0;
  for (const char &c : info.address) { id += c; }
  id += info.port;

  return id;
}


bool ClientSocket::connect(const std::string& host, const uint16_t port) {
  sockaddr_in addr = {0};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  addr.sin_addr.s_addr = INADDR_ANY;

  if (inet_aton(host.c_str(), &addr.sin_addr) < 0) {
    error = strerror(errno);
    return false;
  }

  this->sock_info = addr;
  ssize_t len = sizeof(this->sock_info);
  if (::connect(sock_fd, (sockaddr*)&this->sock_info, len) < 0) {
    error = strerror(errno);
    return false;
  }

  return true;
}

bool ClientSocket::init_tcp_sock() {
  if (is_valid_sock()) {
    error = "Client socket is already set up";
    return false;
  }

  int fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) {
    error = strerror(errno);
    return false;
  }

  sock_fd = fd;
  return true;
}
