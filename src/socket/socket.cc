#include "socket/socket.h"
#include <algorithm>
#include <fmt/base.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <unistd.h>


void Socket::_init_buffers() {
  /*
   * 10 packet buffer and MTU assumed 1500B
   */
  read_buffer.data.resize(1500 * 10);
  read_buffer.clear();
}

Socket::Socket() : sock_fd(-1), sock_info({0}), write_buffer(1500 * 10) {
  _init_buffers();
}

Socket::Socket(int sock_fd) : sock_fd(sock_fd), sock_info({0}), write_buffer(1500 * 10) {
  _init_buffers();
}

Socket::~Socket() {}

std::string_view Socket::get_error_str() { return error; }

const int Socket::get_sock_fd() const { return sock_fd; }

const ConnectionInfo& Socket::get_connection_info() {
  if (parsed_sock_info.address.empty()) {
    parsed_sock_info = ConnectionInfo::parse_from(sock_info);
  }
  return parsed_sock_info;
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

bool Socket::set_nonblocking() {
  int flags = fcntl(sock_fd, F_GETFL, 0);
  if (flags == -1) {
    error = "Failed to get socket flags when attempting to make non-blocking";
    return false;
  }

  if (fcntl(sock_fd, F_SETFL, flags | O_NONBLOCK) == -1) {
    error = "Failed to make socket non-blocking";
    return false;
  }

  return true;
}

SocketBuffer& Socket::read() {
  if (!is_valid_sock()) {
    error = "Attempted to read from an invalid socket";
    read_buffer.clear();
  } else {
    read_buffer.bytes =
        ::read(sock_fd, read_buffer.data.data(), read_buffer.data.size());
  }
  return read_buffer;
}

bool Socket::write(const uint8_t* chunk, size_t len) {
  if (!is_valid_sock()) {
    error = "Attempted to write to an invalid socket";
    write_buffer.clear();
    return false;
  }


  if (chunk && len > 0) { write_buffer.push(chunk, len); }

  /* Start consuming what's in the write buffer, flushing out as much as possible. */
  if (write_buffer.size == 0) { return true; }

  while(write_buffer.size > 0) {
    size_t i0 = write_buffer.i0;
    size_t i1 = std::clamp(write_buffer.i0 + write_buffer.size, 0UL, write_buffer.capacity);

    ssize_t nbytes = ::write(sock_fd, write_buffer.buffer.data() + i0, i1 - i0);
    if (nbytes == 0) { break; }
    write_buffer.erase(nbytes);
  }

  return true;
}

bool Socket::close() {
  int fd = sock_fd;
  sock_fd = -1;

  if(!::close(fd)) {
    error = strerror(errno);
    return false;
  }
  return true;
}
