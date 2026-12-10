#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <oatpp/network/Server.hpp>
#include <oatpp/web/protocol/http/Http.hpp>
#include <oatpp/web/server/HttpConnectionHandler.hpp>
#include <oatpp/web/server/HttpRequestHandler.hpp>
#include <oatpp/web/server/HttpRouter.hpp>
#include <oatpp/web/server/api/ApiController.hpp>
#include <string>
#include <string_view>

namespace common::http {

/**
 * RAII wrapper around oat++ Environment, HttpRouter, HttpConnectionHandler,
 * TCP ConnectionProvider, and network::Server boilerplate.
 */
class HttpServer {
public:
  using Router = oatpp::web::server::HttpRouter;
  using Request = oatpp::web::protocol::http::incoming::Request;
  using Response = oatpp::web::protocol::http::outgoing::Response;
  using Status = oatpp::web::protocol::http::Status;
  using HandlerFn =
      std::function<std::shared_ptr<Response>(const std::shared_ptr<Request> &)>;

  explicit HttpServer(std::string host = "0.0.0.0", std::uint16_t port = 8000);
  ~HttpServer() = default;

  HttpServer(const HttpServer &) = delete;
  HttpServer &operator=(const HttpServer &) = delete;
  HttpServer(HttpServer &&) = delete;
  HttpServer &operator=(HttpServer &&) = delete;

  auto route(std::string_view method, std::string_view path, HandlerFn fn)
      -> HttpServer &;
  auto get(std::string_view path, HandlerFn fn) -> HttpServer &;
  auto post(std::string_view path, HandlerFn fn) -> HttpServer &;

  auto add_controller(
      const std::shared_ptr<oatpp::web::server::api::ApiController> &controller)
      -> HttpServer &;

  auto enable_cors(std::string_view origin = "*") -> HttpServer &;

  auto run() -> void;
  auto stop() -> void;

  auto router() const noexcept -> const std::shared_ptr<Router> & {
    return router_;
  }

  static auto text(Status status, std::string_view body)
      -> std::shared_ptr<Response>;
  static auto json(Status status, std::string_view body)
      -> std::shared_ptr<Response>;

private:
  struct EnvGuard {
    EnvGuard();
    ~EnvGuard();
  };

  EnvGuard env_;
  std::string host_;
  std::uint16_t port_;
  std::shared_ptr<Router> router_;
  std::shared_ptr<oatpp::web::server::HttpConnectionHandler> handler_;
  std::shared_ptr<oatpp::network::Server> server_;
};

} // namespace common::http
