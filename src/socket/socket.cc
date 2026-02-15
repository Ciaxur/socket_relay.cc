#include "socket/socket.h"

Socket::Socket() : sock_fd(-1), sock_info({0}) {}
Socket::Socket(int sock_fd) : sock_fd(sock_fd), sock_info({0}) {}

Socket::~Socket() {
  if (is_valid_sock() && close(sock_fd) < 0) {
    const char *err = strerror(errno);
    fmt::println("Failed to close socket: {}", err);
  }
}

std::string_view Socket::get_error_str() { return error; }

ConnectionInfo Socket::get_connection_info() {
  return ConnectionInfo::parse_from(sock_info);
}

bool Socket::is_valid_sock() { return sock_fd > -1; }

bool Socket::set_socket_option(int level, int opt_name, const int opt_val) {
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

