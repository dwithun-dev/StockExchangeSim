#pragma once

#include <charconv>
#include <concepts>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>

namespace common::config {

struct StringHash {
  using is_transparent = void;
  auto operator()(std::string_view sv) const noexcept -> std::size_t {
    return std::hash<std::string_view>{}(sv);
  }
};

class Env {
public:
  using Map =
      std::unordered_map<std::string, std::string, StringHash, std::equal_to<>>;

  Env() = default;

  static auto parse(std::string_view content) -> Env;
  static auto load_file(const std::filesystem::path &path = ".env") -> Env;

  auto contains(std::string_view key) const noexcept -> bool;
  auto get(std::string_view key) const noexcept
      -> std::optional<std::string_view>;
  auto get_or(std::string_view key, std::string_view fallback) const noexcept
      -> std::string_view;
  auto require(std::string_view key) const -> std::string_view;

  template <std::integral T>
  auto get_int(std::string_view key) const -> std::optional<T> {
    auto val = get(key);
    if (!val || val->empty()) {
      return std::nullopt;
    }
    T parsed{};
    const char *begin = val->data();
    const char *end = begin + val->size();
    auto [ptr, ec] = std::from_chars(begin, end, parsed);
    if (ec != std::errc{} || ptr != end) {
      throw std::invalid_argument("Invalid integer for env key: " +
                                  std::string(key));
    }
    return parsed;
  }

  template <std::integral T>
  auto get_int_or(std::string_view key, T fallback) const -> T {
    return get_int<T>(key).value_or(fallback);
  }

  auto apply_to_process(bool overwrite = false) const -> void;
  auto entries() const noexcept -> const Map & { return vars_; }

private:
  Map vars_;
};

} // namespace common::config
