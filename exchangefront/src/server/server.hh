#include "ioengine/ioengine.hh"
#include <arpa/inet.h>
#include <coroutine>
#include <cstdint>
#include <deque>
#include <exception>
#include <memory>
#include <optional>
#include <string>
#include <sys/socket.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace server {

enum class Connection_T { FIRM, BROKER };
/*
  @ Client Connection Object
 */
class ClientConnection {
public:
  ClientConnection(int fd, std::string client_id, Connection_T conn_T)
      : fd_{fd}, client_id_{client_id}, conn_T_{conn_T} {}
  ClientConnection(const ClientConnection &) = delete;
  ClientConnection &operator=(ClientConnection &) = delete;
  ClientConnection(ClientConnection &&other) noexcept
      : fd_{std::exchange(other.fd_, -1)} {}
  ClientConnection &operator=(ClientConnection &&other) noexcept {
    if (this != &other) {
      if (fd_ >= 0) {
        ::close(fd_);
      }
    }
    fd_ = std::exchange(other.fd_, -1);
    client_id_ = std::move(other.client_id_);
    conn_T_ = other.conn_T_;
    return *this;
  }
  ~ClientConnection() {
    if (fd_ > 0) {
      ::close(fd_);
    }
  };
  auto get_client_id() const -> std::string { return client_id_; }

  auto get_fd() const -> int { return fd_; }

private:
  int fd_;
  std::string client_id_;
  Connection_T conn_T_;
};

class worker {
public:
  worker() = default;
  ~worker() = default;

  template <typename F>
  auto push(F &&fn) -> void {
    tasks_.push_back(make_task(std::forward<F>(fn)));
  }

  auto run_once() -> bool {
    if (tasks_.empty()) {
      return false;
    }
    Task t = std::move(tasks_.front());
    tasks_.pop_front();
    t.resume();
    return true;
  }

  auto run_all() -> void {
    while (run_once()) {
    }
  }

private:
  struct Task {
    struct promise_type {
      Task get_return_object() noexcept {
        return Task{std::coroutine_handle<promise_type>::from_promise(*this)};
      }
      std::suspend_always initial_suspend() noexcept { return {}; }
      std::suspend_always final_suspend() noexcept { return {}; }
      void return_void() noexcept {}
      void unhandled_exception() {
        std::rethrow_exception(std::current_exception());
      }
    };

    explicit Task(std::coroutine_handle<promise_type> h) noexcept
        : handle_(h) {}
    ~Task() {
      if (handle_)
        handle_.destroy();
    }
    Task &operator=(const Task &) = delete;
    Task(Task &&other) noexcept
        : handle_(std::exchange(other.handle_, nullptr)) {}
    Task &operator=(Task &&other) noexcept {
      if (this != &other) {
        if (handle_) {
          handle_.destroy();
        }
        handle_ = std::exchange(other.handle_, nullptr);
      }
      return *this;
    }
    auto resume() -> void {
      if (handle_ && !handle_.done())
        handle_.resume();
    }

  private:
    std::coroutine_handle<promise_type> handle_ = nullptr;
  };

  template <typename F>
  static Task make_task(F fn) {
    fn();
    co_return;
  }

  std::deque<Task> tasks_;
};

/*
  @ Server Class
  */
class Server {
public:
  Server(std::string addr, std::uint16_t PORT)
      : event_loop_(std::make_unique<io::EventLoop>()),
        worker_(std::make_unique<worker>()), addr_{addr}, PORT_{PORT} {}
  auto start() -> void;

private:
  std::unique_ptr<io::EventLoop> event_loop_;
  std::unique_ptr<worker> worker_;
  std::string addr_;
  std::uint16_t PORT_;
  std::vector<ClientConnection> client_connections_;

  auto get_conn_(std::string &client_id) const -> std::optional<int>;
  auto rm_conn_(int client_fd) -> void;
};

} // namespace server
