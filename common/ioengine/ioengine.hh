#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <sys/epoll.h>
#include <vector>
namespace io {

class EventLoop {
public:
  explicit EventLoop(std::size_t max_events = 64);
  ~EventLoop();
  EventLoop(const EventLoop &) = delete;
  EventLoop &operator=(const EventLoop &) = delete;
  EventLoop(EventLoop &&) noexcept;
  EventLoop &operator=(EventLoop &&) noexcept;

  auto add(int fd, std::uint32_t events) -> void;
  auto modify(int fd, std::uint32_t events) -> void;
  auto remove(int fd) -> void;

  auto wait(int timeout_ms = -1) -> std::span<const epoll_event>;

private:
  auto ctl(int op, int fd, std::uint32_t events) -> void;
  int epfd_{-1};
  std::vector<epoll_event> events_;
};

} // namespace io
