#include "socket/socket.h"
#include <arpa/inet.h>
#include <cassert>
#include <cstring>
#include <fmt/base.h>
#include <fmt/format.h>
#include <memory>
#include <string_view>
#include <sys/epoll.h>

const std::string log_get_client_prefix_str(ClientSocket* client) {
  const ConnectionInfo &info = client->get_connection_info();
  return fmt::format("client[{}:{} | fd={}]", info.address, info.port,
                     client->get_sock_fd());
}


bool RelayTCPServer::_accept(ClientSocket *csock) {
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

RelayTCPServer::RelayTCPServer() : Socket() {
  this->sock_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (sock_fd < 0) {
    error = strerror(errno);
    return;
  }
}

bool RelayTCPServer::init_server(const uint16_t port, const int backlog) {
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

bool RelayTCPServer::init_relay_client(const std::string& host, const uint16_t port) {
  upstream_client = std::make_unique<ClientSocket>();

  if (!upstream_client->init_tcp_sock()) {
    error = upstream_client->error;
    upstream_client.reset();
    return false;
  }

  if (!upstream_client->connect(host, port)) {
    error = fmt::format("connect({}:{}): {}", host, port,
                        upstream_client->error);
    upstream_client.reset();
    return false;
  }

  fmt::println("{}: Upstream connection established",
               log_get_client_prefix_str(upstream_client.get()));
  return true;
}

bool RelayTCPServer::serve() {
  assert(upstream_client.get() != nullptr && "An upstream connection is required");

  this->set_nonblocking();

  int epollfd = epoll_create1(0);
  assert(epollfd >= 0 && "Failed to create epoll fd");

  /* Register server socket fd within epoll. */
  {
    epoll_event ev;
    ev.events = EPOLLIN;
    ev.data.fd = sock_fd;
    ev.data.ptr = this;

    assert(epoll_ctl(epollfd, EPOLL_CTL_ADD, sock_fd, &ev) != -1 &&
           "Failed to register server socket with epoll");
  }


  /* Register upstream socket fd within epoll. */
  {
    epoll_event ev;
    ev.events = EPOLLIN;
    ev.data.fd = upstream_client->sock_fd;
    ev.data.ptr = upstream_client.get();

    assert(epoll_ctl(epollfd, EPOLL_CTL_ADD, upstream_client->sock_fd, &ev) != -1 &&
           "Failed to register upstream socket with epoll");
  }


  constexpr size_t MAX_EVENTS = 10;
  epoll_event events[MAX_EVENTS];

  fmt::println("Server fd={}", sock_fd);

  bool is_running = true;
  while(is_running) {
    int nfds = epoll_wait(epollfd, events, MAX_EVENTS, -1);
    assert(nfds != -1);

    for (int i = 0; i < nfds; i++) {
      epoll_event& event = events[i];
      Socket* s = (Socket*)event.data.ptr;


      /* Handle server events */
      if (s->sock_fd == sock_fd) {
        std::shared_ptr<ClientSocket> csock = std::make_shared<ClientSocket>();

        if (!_accept(csock.get())) {
          fmt::println("Failed to accept client connection: {}",
                       csock->get_error_str());
          continue;
        }

        if (!csock->set_nonblocking()) {
          fmt::println("Failed to set client socket to non-blocking: {}",
                       csock->get_error_str());
          csock->close();
          continue;
        }

        const ConnectionInfo client_info = csock->get_connection_info();
        fmt::println("{}: Connected with id[{}]",
                     log_get_client_prefix_str(csock.get()), csock->get_id());

        this->client_connections.insert({ csock->get_id(), csock });

        /* Register client within epoll */
        epoll_event ev;
        ev.data.fd = csock->sock_fd;
        ev.data.ptr = csock.get();
        ev.events = EPOLLIN; // TODO: also do EPOLLOUT
        if (epoll_ctl(epollfd, EPOLL_CTL_ADD, csock->sock_fd, &ev) == -1) {
          error = strerror(errno);
          fmt::println("Failed to register client with epoll: {}", error);
          csock->close();
          client_connections.erase(csock->get_id());
        }
      }

      /* Handle upstream client connection, for which to relay to downstream clients */
      else if (s->sock_fd == upstream_client->sock_fd) {
        ClientSocket* s = (ClientSocket*)event.data.ptr;
        assert(s->sock_fd != this->sock_fd);

        fmt::println(
          "{}: [UPSTREAM] triggered event EPOLLIN:{} | EPOLLOUT:{}",
          log_get_client_prefix_str(s),
          event.events & EPOLLIN,
          event.events & EPOLLOUT
        );

        if (event.events & EPOLLIN) {
          SocketBuffer& sb = s->read();
          if (sb.bytes <= 0) {
            fmt::println("{}: Upstream connection closed! Closing all connections.", log_get_client_prefix_str(s));

            epoll_ctl(epollfd, EPOLL_CTL_DEL, s->sock_fd, &event);
            is_running = false;
            break;
          }

          // NOTE: For now, we're ignoring the newline such that it's printable. But for the future,
          // we don't want that. Packets won't be ASCII.
          size_t data_len = sb.bytes;
          if (sb.data[data_len - 1] == '\n') data_len--;
          std::string_view sv((char *)sb.data.data(), data_len);
          fmt::println("{}: read[{}B] -> '{}'", log_get_client_prefix_str(s), sb.bytes, sv);
        }
      }

      /* Handle downstream client events */
      else {
        ClientSocket* s = (ClientSocket*)event.data.ptr;
        assert(s->sock_fd != this->sock_fd);

        fmt::println(
          "{}: [DOWNSTREAM] triggered event EPOLLIN:{} | EPOLLOUT:{}",
          log_get_client_prefix_str(s),
          event.events & EPOLLIN,
          event.events & EPOLLOUT
        );

        if (event.events & EPOLLIN) {
          SocketBuffer& sb = s->read();
          if (sb.bytes <= 0) {
            fmt::println("{}: Connection closed", log_get_client_prefix_str(s));

            epoll_ctl(epollfd, EPOLL_CTL_DEL, s->sock_fd, &event);
            client_connections.erase(s->get_id());
            fmt::println("DEBUG: remaining clients: {}", client_connections.size());
            break;
          }

          // NOTE: For now, we're ignoring the newline such that it's printable. But for the future,
          // we don't want that. Packets won't be ASCII.
          size_t data_len = sb.bytes;
          if (sb.data[data_len - 1] == '\n') data_len--;
          std::string_view sv((char *)sb.data.data(), data_len);
          fmt::println("{}: read[{}B] -> '{}'", log_get_client_prefix_str(s), sb.bytes, sv);
        }
      }
    }
  }

  ::close(epollfd);
  for (auto &c : client_connections) { c.second->close(); }
  this->close();
  return true;
}


