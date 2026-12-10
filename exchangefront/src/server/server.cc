#include "server.hh"
#include <cerrno>
#include <cstddef>
#include <netinet/in.h>
#include <optional>
#include <print>
#include <stdexcept>
#include <string_view>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

auto server::Server::start() -> void {
  int serverSocket = ::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
  if (serverSocket < 0) {
    throw std::runtime_error("Failed to create socket!");
  }

  int opt = 1;
  if (::setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) <
      0) {
    ::close(serverSocket);
    throw std::runtime_error("Failed to set SO_REUSEADDR!");
  }

  sockaddr_in serverAddress{};
  serverAddress.sin_family = AF_INET;
  serverAddress.sin_port = htons(this->PORT_);
  serverAddress.sin_addr.s_addr = INADDR_ANY;

  if (::bind(serverSocket, reinterpret_cast<struct sockaddr *>(&serverAddress),
             sizeof(serverAddress)) < 0) {
    ::close(serverSocket);
    throw std::invalid_argument("Error binding socket!");
  }

  if (::listen(serverSocket, SOMAXCONN) < 0) {
    ::close(serverSocket);
    throw std::runtime_error("Error listening on socket!");
  }

  std::println("Server is listening on port {}", this->PORT_);
  event_loop_->add(serverSocket, EPOLLIN);

  while (true) {
    for (const auto &ev : event_loop_->wait()) {
      if (ev.data.fd == serverSocket) {
        while (true) {
          int clientFd =
              ::accept4(serverSocket, nullptr, nullptr, SOCK_NONBLOCK);
          if (clientFd < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
              break;
            }
            if (errno == EINTR) {
              continue;
            }
            break;
          }
          client_connections_.emplace_back(
              ClientConnection(clientFd, "", Connection_T::FIRM));
          event_loop_->add(clientFd, EPOLLIN);
          std::println("Client connected: fd {}", clientFd);
        }
      } else {
        int clientFd = ev.data.fd;
        if (ev.events & EPOLLIN) {
          worker_->push([this, clientFd] {
            char buffer[1024];
            while (true) {
              ssize_t n = ::recv(clientFd, buffer, sizeof(buffer), 0);
              if (n > 0) {
                std::string_view msg(buffer, static_cast<std::size_t>(n));
                std::println("Message from client {}: {}", clientFd, msg);
              } else if (n == 0) {
                std::println("Client disconnected: fd {}", clientFd);
                rm_conn_(clientFd);
                break;
              } else {
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                  break;
                }
                if (errno == EINTR) {
                  continue;
                }
                rm_conn_(clientFd);
                break;
              }
            }
          });
        } else if (ev.events & (EPOLLERR | EPOLLHUP)) {
          std::println("Client closed/error: fd {}", clientFd);
          rm_conn_(clientFd);
        }
      }
    }
    worker_->run_all();
  }

  ::close(serverSocket);
}

auto server::Server::get_conn_(std::string &client_id) const
    -> std::optional<int> {
  if (client_id.empty()) {
    return std::nullopt;
  }

  for (auto const &client_conn : client_connections_) {
    if (client_conn.get_client_id() == client_id) {
      return client_conn.get_fd();
    }
  }

  return std::nullopt;
}

auto server::Server::rm_conn_(int client_fd) -> void {
  event_loop_->remove(client_fd);

  std::erase_if(client_connections_, [client_fd](const ClientConnection &conn) {
    return conn.get_fd() == client_fd;
  });
}
