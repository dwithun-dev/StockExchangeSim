#include "server.hh"
#include <netinet/in.h>
#include <print>
#include <stdexcept>
#include <string_view>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

auto server::Server::start() -> void {
  int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
  int opt = 1;
  if (setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) <
      0) {
    close(serverSocket);
    throw std::runtime_error("Failed to set SO_REUSEADDR!");
  }

  sockaddr_in serverAddress;
  serverAddress.sin_family = AF_INET;
  serverAddress.sin_port = htons(this->PORT_);
  serverAddress.sin_addr.s_addr = INADDR_ANY;

  if (bind(serverSocket, reinterpret_cast<struct sockaddr *>(&serverAddress),
           sizeof serverAddress) < 0) {
    close(serverSocket);
    throw std::invalid_argument("Error binding socket!");
  }

  std::println("Server is listening on port {}", this->PORT_);
  listen(serverSocket, SOMAXCONN);
  int clientSocket = accept(serverSocket, nullptr, nullptr);
  // client_connections_.push_back(clientSocket);
  char buffer[1024];
  ssize_t bytes_received = recv(clientSocket, buffer, sizeof buffer, 0);

  if (bytes_received > 0) {
    std::string_view msg(buffer, static_cast<size_t>(bytes_received));
    std::println("Message from client: {}", msg);
  }
  close(serverSocket);
}
