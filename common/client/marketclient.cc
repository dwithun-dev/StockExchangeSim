#include "client/marketclient.hh"

#include <arpa/inet.h>
#include <cerrno>
#include <netinet/in.h>
#include <stdexcept>
#include <sys/socket.h>
#include <sys/types.h>
#include <system_error>
#include <unistd.h>
#include <utility>

namespace client {

MarketClient::MarketClient(std::string address, std::uint16_t port)
    : port_{port}, address_{std::move(address)} {
  fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
  if (fd_ < 0) {
    throw std::system_error(errno, std::system_category(), "socket");
  }

  sockaddr_in svraddr{};
  svraddr.sin_family = AF_INET;
  svraddr.sin_port = htons(port_);

  int pton_rc = ::inet_pton(AF_INET, address_.c_str(), &svraddr.sin_addr);
  if (pton_rc == 0) {
    close();
    throw std::invalid_argument("Invalid IPv4 address: " + address_);
  }
  if (pton_rc < 0) {
    int err = errno;
    close();
    throw std::system_error(err, std::system_category(), "inet_pton");
  }

  if (::connect(fd_, reinterpret_cast<const sockaddr *>(&svraddr),
                sizeof(svraddr)) < 0) {
    int err = errno;
    close();
    throw std::system_error(err, std::system_category(), "connect");
  }
}

MarketClient::~MarketClient() { close(); }

MarketClient::MarketClient(MarketClient &&other) noexcept
    : fd_{std::exchange(other.fd_, -1)}, port_{other.port_},
      address_{std::move(other.address_)} {}

MarketClient &MarketClient::operator=(MarketClient &&other) noexcept {
  if (this != &other) {
    close();
    fd_ = std::exchange(other.fd_, -1);
    port_ = other.port_;
    address_ = std::move(other.address_);
  }
  return *this;
}

auto MarketClient::close() noexcept -> void {
  if (fd_ >= 0) {
    ::close(fd_);
    fd_ = -1;
  }
}

auto MarketClient::send_all(std::span<const std::uint8_t> data) -> void {
  std::size_t total = 0;
  while (total < data.size()) {
    ssize_t n = ::send(fd_, data.data() + total, data.size() - total, 0);
    if (n < 0) {
      if (errno == EINTR) {
        continue;
      }
      throw std::system_error(errno, std::system_category(), "send");
    }
    if (n == 0) {
      throw std::runtime_error("send returned 0 bytes");
    }
    total += static_cast<std::size_t>(n);
  }
}

auto MarketClient::recv_some(std::span<std::uint8_t> buf) -> std::size_t {
  if (buf.empty()) {
    return 0;
  }
  while (true) {
    ssize_t n = ::recv(fd_, buf.data(), buf.size(), 0);
    if (n < 0) {
      if (errno == EINTR) {
        continue;
      }
      throw std::system_error(errno, std::system_category(), "recv");
    }
    return static_cast<std::size_t>(n);
  }
}

} // namespace client
