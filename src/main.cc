#include <cassert>
#include <cstdint>
#include <fmt/base.h>
#include <fmt/format.h>
#include <netinet/in.h>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

#include "socket/socket.h"
#include <arpa/inet.h>

void print_help(const char* bin) {
  fmt::println("Usage: {} [listen_local_port] [remote_client_address] [remote_client_port]", bin);
}

int main(int argc, char** argv) {
  if (argc < 4) {
    print_help(argv[0]);
    return 1;
  }

  uint16_t server_port = std::stoi(argv[1]);
  const char* remote_client_addr = argv[2];
  uint16_t remote_client_port = std::stoi(argv[3]);


  RelayTCPServer srv;
  if (!srv.is_valid_sock()) {
    fmt::println("Failed to create tcp socket: {}", srv.get_error_str());
    return 1;
  }

  if (!srv.set_socket_option(SOL_SOCKET, SO_REUSEADDR, 1)) {
    fmt::println("Failed to set socket option: {}", srv.get_error_str());
    return 1;
  }

  if (!srv.init_relay_client(remote_client_addr, remote_client_port)) {
    fmt::println("Failed to initialize relay client: {}", srv.get_error_str());
    return 1;
  }

  if (!srv.init_server(server_port, 10)) {
    fmt::println("Failed to initialize server on port {}: {}", srv.port,
                 srv.get_error_str());
    return 1;
  }

  fmt::println("Listening on ::{}", srv.port);
  if(!srv.serve()) {
    fmt::println("Failed to serve: {}", srv.get_error_str());
    srv.close();
    return 1;
  }

  srv.close();
  return 0;
};
