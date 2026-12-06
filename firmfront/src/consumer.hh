#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <netinet/in.h>

#include <sys/socket.h>
#include <unistd.h>

class Consumer {
public:
  using Handler = std::function<void(const std::uint8_t *, std::size_t)>;
  Consumer(std::uint8_t port, Handler on_packet);
  ~Consumer();
  Consumer(const Consumer &) = delete;
  Consumer &operator=(const Consumer &) = delete;
  auto run() -> void;

private:
  int fd_{-1};
  std::atomic<bool> running_{true};
  Handler on_packet_;
};
