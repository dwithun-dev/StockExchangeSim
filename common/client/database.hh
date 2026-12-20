#pragma once

#include <cstddef>
#include <pqxx/pqxx>
#include <string>
#include <vector>

namespace client {

class Database {
public:
  explicit Database(std::string conn_str, std::size_t pool_size = 4);
  ~Database() = default;

  Database(const Database &) = delete;
  Database &operator=(const Database &) = delete;
  Database(Database &&) = default;
  Database &operator=(Database &&) = default;

  auto size() const noexcept -> std::size_t { return conn_pool_.size(); }
  auto connection(std::size_t index = 0) -> pqxx::connection &;

private:
  auto connect_() -> bool;

  std::string connection_string_;
  std::size_t pool_size_{0};
  std::vector<pqxx::connection> conn_pool_;
};

} // namespace client
