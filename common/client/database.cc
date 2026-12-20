#include "client/database.hh"

#include <stdexcept>
#include <utility>

namespace client {

Database::Database(std::string conn_str, std::size_t pool_size)
    : connection_string_{std::move(conn_str)}, pool_size_{pool_size} {
  if (pool_size_ == 0) {
    throw std::invalid_argument("Database pool_size must be > 0");
  }
  conn_pool_.reserve(pool_size_);
  connect_();
}

auto Database::connection(std::size_t index) -> pqxx::connection & {
  return conn_pool_.at(index);
}

auto Database::connect_() -> bool {
  try {
    for (std::size_t i = 0; i < pool_size_; ++i) {
      conn_pool_.emplace_back(connection_string_);
    }
    return true;
  } catch (const pqxx::broken_connection &er) {
    throw std::runtime_error(er.what());
  }
}

} // namespace client
