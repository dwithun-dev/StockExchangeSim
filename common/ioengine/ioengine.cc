#include "ioengine.hh"
#include <cerrno>
#include <fcntl.h>
#include <span>
#include <stdexcept>
#include <sys/epoll.h>
#include <system_error>
#include <unistd.h>
#include <utility>

namespace io {

auto set_nonblocking(int fd) -> void {
  int flags = ::fcntl(fd, F_GETFL, 0);
  if (flags < 0)
    throw std::system_error(errno, std::system_category(), "fcntl(F_GETFL)");
  if (::fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) {
    throw std::system_error(errno, std::system_category(), "fcntl(F_SETFL)");
  }
}

EventLoop::EventLoop(std::size_t max_events) {
  if (max_events == 0) {
    throw std::invalid_argument("max events must be >0");
  }
  epfd_ = ::epoll_create1(EPOLL_CLOEXEC);
  if (epfd_ < 0) {
    throw std::system_error(errno, std::system_category(), "epoll_create1");
  }
  events_.resize(max_events);
}

EventLoop::~EventLoop() {
  if (epfd_ > 0) {
    ::close(this->epfd_);
  }
}

EventLoop::EventLoop(EventLoop &&other) noexcept
    : epfd_(std::exchange(other.epfd_, -1)), events_(std::move(other.events_)) {
}

EventLoop &EventLoop::operator=(EventLoop &&other) noexcept {
  if (this != &other) {
    if (epfd_ > 0) {
      ::close(epfd_);
    }
    epfd_ = std::exchange(other.epfd_, -1);
    events_ = std::move(other.events_);
  }
  return *this;
}

auto EventLoop::ctl(int op, int fd, std::uint32_t events) -> void {
  epoll_event ev{};
  ev.events = events;
  ev.data.fd = fd;
  if (::epoll_ctl(epfd_, op, fd, &ev) < 0) {
    throw std::system_error(errno, std::system_category(), "epoll_ctl");
  }
}

auto EventLoop::add(int fd, std::uint32_t events) -> void {
  ctl(EPOLL_CTL_ADD, fd, events);
}

auto EventLoop::modify(int fd, std::uint32_t events) -> void {
  ctl(EPOLL_CTL_MOD, fd, events);
}

auto EventLoop::remove(int fd) -> void {
  if (::epoll_ctl(epfd_, EPOLL_CTL_DEL, fd, nullptr) < 0) {
    throw std::system_error(errno, std::system_category(), "epoll_ctl(DEL)");
  }
}

auto EventLoop::wait(int timeout_ms) -> std::span<const epoll_event> {
  int n = ::epoll_wait(epfd_, events_.data(), static_cast<int>(events_.size()),
                       timeout_ms);
  if (n < 0) {
    if (errno == EINTR) {
      return {};
    }
    throw std::system_error(errno, std::system_category(), "epoll_wait");
  }
  return {events_.data(), static_cast<std::size_t>(n)};
}

} // namespace io
