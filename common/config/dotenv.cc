#include "config/dotenv.hh"

#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <system_error>

namespace common::config {

namespace {

auto trim_left(std::string_view sv) noexcept -> std::string_view {
  while (!sv.empty() && (sv.front() == ' ' || sv.front() == '\t')) {
    sv.remove_prefix(1);
  }
  return sv;
}

auto trim_right(std::string_view sv) noexcept -> std::string_view {
  while (!sv.empty() && (sv.back() == ' ' || sv.back() == '\t')) {
    sv.remove_suffix(1);
  }
  return sv;
}

auto trim(std::string_view sv) noexcept -> std::string_view {
  return trim_right(trim_left(sv));
}

auto check_trailing_comment(std::string_view trailing, std::size_t line_no)
    -> void {
  auto rest = trim_left(trailing);
  if (!rest.empty() && rest.front() != '#') {
    throw std::runtime_error("Unexpected trailing characters in .env at line " +
                             std::to_string(line_no));
  }
}

auto parse_double_quoted(std::string_view raw, std::size_t line_no)
    -> std::string {
  std::string out;
  bool closed = false;
  std::size_t i = 1;
  for (; i < raw.size(); ++i) {
    char c = raw[i];
    if (c == '\\' && i + 1 < raw.size()) {
      char next = raw[++i];
      switch (next) {
      case 'n':
        out.push_back('\n');
        break;
      case 'r':
        out.push_back('\r');
        break;
      case 't':
        out.push_back('\t');
        break;
      case '"':
        out.push_back('"');
        break;
      case '\\':
        out.push_back('\\');
        break;
      default:
        out.push_back(next);
        break;
      }
      continue;
    }
    if (c == '"') {
      closed = true;
      ++i;
      break;
    }
    out.push_back(c);
  }

  if (!closed) {
    throw std::runtime_error("Unterminated double quote in .env at line " +
                             std::to_string(line_no));
  }
  check_trailing_comment(raw.substr(i), line_no);
  return out;
}

auto parse_single_quoted(std::string_view raw, std::size_t line_no)
    -> std::string {
  std::size_t close_pos = raw.find('\'', 1);
  if (close_pos == std::string_view::npos) {
    throw std::runtime_error("Unterminated single quote in .env at line " +
                             std::to_string(line_no));
  }
  check_trailing_comment(raw.substr(close_pos + 1), line_no);
  return std::string(raw.substr(1, close_pos - 1));
}

auto parse_unquoted(std::string_view raw) -> std::string {
  if (raw.empty() || raw.front() == '#') {
    return {};
  }
  for (std::size_t i = 1; i < raw.size(); ++i) {
    if (raw[i] == '#' && (raw[i - 1] == ' ' || raw[i - 1] == '\t')) {
      return std::string(trim_right(raw.substr(0, i)));
    }
  }
  return std::string(trim_right(raw));
}

auto parse_value(std::string_view raw, std::size_t line_no) -> std::string {
  raw = trim_left(raw);
  if (raw.empty()) {
    return {};
  }
  if (raw.front() == '"') {
    return parse_double_quoted(raw, line_no);
  }
  if (raw.front() == '\'') {
    return parse_single_quoted(raw, line_no);
  }
  return parse_unquoted(raw);
}

} // namespace

auto Env::parse(std::string_view content) -> Env {
  Env env;
  std::size_t line_no = 0;
  std::size_t pos = 0;

  while (pos <= content.size()) {
    ++line_no;
    std::size_t nl = content.find('\n', pos);
    std::string_view line = (nl == std::string_view::npos)
                                ? content.substr(pos)
                                : content.substr(pos, nl - pos);
    if (!line.empty() && line.back() == '\r') {
      line.remove_suffix(1);
    }

    auto trimmed = trim_left(line);
    if (!trimmed.empty() && trimmed.front() != '#') {
      if (trimmed.starts_with("export") && trimmed.size() > 6 &&
          (trimmed[6] == ' ' || trimmed[6] == '\t')) {
        trimmed = trim_left(trimmed.substr(6));
      }

      std::size_t eq = trimmed.find('=');
      if (eq == std::string_view::npos) {
        throw std::runtime_error("Invalid .env entry at line " +
                                 std::to_string(line_no) + ": missing '='");
      }

      std::string_view key = trim(trimmed.substr(0, eq));
      if (key.empty()) {
        throw std::runtime_error("Empty key in .env at line " +
                                 std::to_string(line_no));
      }

      std::string value = parse_value(trimmed.substr(eq + 1), line_no);
      env.vars_.insert_or_assign(std::string(key), std::move(value));
    }

    if (nl == std::string_view::npos) {
      break;
    }
    pos = nl + 1;
  }

  return env;
}

auto Env::load_file(const std::filesystem::path &path) -> Env {
  std::ifstream file(path, std::ios::in | std::ios::binary);
  if (!file) {
    throw std::system_error(errno, std::system_category(),
                            "Failed to open .env file: " + path.string());
  }
  std::ostringstream ss;
  ss << file.rdbuf();
  return parse(ss.str());
}

auto Env::contains(std::string_view key) const noexcept -> bool {
  return vars_.find(key) != vars_.end();
}

auto Env::get(std::string_view key) const noexcept
    -> std::optional<std::string_view> {
  auto it = vars_.find(key);
  if (it == vars_.end()) {
    return std::nullopt;
  }
  return it->second;
}

auto Env::get_or(std::string_view key,
                 std::string_view fallback) const noexcept -> std::string_view {
  return get(key).value_or(fallback);
}

auto Env::require(std::string_view key) const -> std::string_view {
  auto val = get(key);
  if (!val) {
    throw std::runtime_error("Missing required env key: " + std::string(key));
  }
  return *val;
}

auto Env::apply_to_process(bool overwrite) const -> void {
  for (const auto &[key, val] : vars_) {
    if (::setenv(key.c_str(), val.c_str(), overwrite ? 1 : 0) != 0) {
      throw std::system_error(errno, std::system_category(), "setenv");
    }
  }
}

} // namespace common::config
