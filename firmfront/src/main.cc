#include "client/database.hh"
#include "config/dotenv.hh"
#include "utils.hh"
#include <cstdio>
#include <exception>
#include <print>
#include <string>
#include <utility>

int main() {
  try {
    auto env = common::config::Env::load_file(".env");
    auto conn_str = std::string(env.require("DATABASE_URL"));
    auto pool_size = env.get_int_or<std::size_t>("DB_POOL_SIZE", 4);

    client::Database database(std::move(conn_str), pool_size);
    std::println("Build Success (DB pool size: {})", database.size());
  } catch (const std::exception &e) {
    std::println(stderr, "Startup error: {}", e.what());
    return 1;
  }
  return 0;
}
