#include "socket/socket.h"

ClientSocket::ClientSocket(int sock_fd, sockaddr_in sock_info)
    : Socket(sock_fd) {
  this->sock_info = sock_info;
}
