#include <cassert>
#include <fmt/base.h>
#include <fmt/format.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#include <arpa/inet.h>
#include "socket/socket.h"

#define TODO(s) assert(0 && "TODO: " s)
#define IMPLEMENT(s) assert(0 && "IMPLEMENT: " s)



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
