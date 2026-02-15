#include "socket/socket.h"
#include <cassert>
#include <cstdint>
#include <fmt/format.h>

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
