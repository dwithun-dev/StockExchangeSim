#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

namespace client {

class MarketClient {
public:
  explicit MarketClient(std::string address, std::uint16_t port);
  ~MarketClient();

  MarketClient(const MarketClient &) = delete;
  MarketClient &operator=(const MarketClient &) = delete;
  MarketClient(MarketClient &&other) noexcept;
  MarketClient &operator=(MarketClient &&other) noexcept;

  auto fd() const noexcept -> int { return fd_; }
  auto is_connected() const noexcept -> bool { return fd_ >= 0; }

  auto send_all(std::span<const std::uint8_t> data) -> void;
  auto recv_some(std::span<std::uint8_t> buf) -> std::size_t;
  auto close() noexcept -> void;

private:
  int fd_{-1};
  std::uint16_t port_{0};
  std::string address_;
};

} // namespace client
