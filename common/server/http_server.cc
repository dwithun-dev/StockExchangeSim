#include "server/http_server.hh"

#include <oatpp/core/base/Environment.hpp>
#include <oatpp/network/Address.hpp>
#include <oatpp/network/tcp/server/ConnectionProvider.hpp>
#include <oatpp/web/protocol/http/outgoing/ResponseFactory.hpp>
#include <oatpp/web/server/interceptor/AllowCorsGlobal.hpp>
#include <print>
#include <utility>

namespace common::http {

namespace {

class LambdaHandler final : public oatpp::web::server::HttpRequestHandler {
public:
  explicit LambdaHandler(HttpServer::HandlerFn fn) : fn_{std::move(fn)} {}

  auto handle(const std::shared_ptr<IncomingRequest> &request)
      -> std::shared_ptr<OutgoingResponse> override {
    return fn_(request);
  }

private:
  HttpServer::HandlerFn fn_;
};

auto to_oatpp_string(std::string_view sv) -> oatpp::String {
  return oatpp::String(sv.data(), static_cast<v_buff_size>(sv.size()));
}

auto make_response(HttpServer::Status status, std::string_view body,
                   const char *content_type)
    -> std::shared_ptr<HttpServer::Response> {
  auto resp = oatpp::web::protocol::http::outgoing::ResponseFactory::
      createResponse(status, to_oatpp_string(body));
  resp->putHeader(oatpp::web::protocol::http::Header::CONTENT_TYPE,
                  content_type);
  return resp;
}

} // namespace

HttpServer::EnvGuard::EnvGuard() { oatpp::base::Environment::init(); }

HttpServer::EnvGuard::~EnvGuard() { oatpp::base::Environment::destroy(); }

HttpServer::HttpServer(std::string host, std::uint16_t port)
    : host_{std::move(host)}, port_{port}, router_{Router::createShared()},
      handler_{oatpp::web::server::HttpConnectionHandler::createShared(
          router_)} {}

auto HttpServer::route(std::string_view method, std::string_view path,
                       HandlerFn fn) -> HttpServer & {
  router_->route(to_oatpp_string(method), to_oatpp_string(path),
                 std::make_shared<LambdaHandler>(std::move(fn)));
  return *this;
}

auto HttpServer::get(std::string_view path, HandlerFn fn) -> HttpServer & {
  return route("GET", path, std::move(fn));
}

auto HttpServer::post(std::string_view path, HandlerFn fn) -> HttpServer & {
  return route("POST", path, std::move(fn));
}

auto HttpServer::add_controller(
    const std::shared_ptr<oatpp::web::server::api::ApiController> &controller)
    -> HttpServer & {
  router_->addController(controller);
  return *this;
}

auto HttpServer::enable_cors(std::string_view origin) -> HttpServer & {
  handler_->addRequestInterceptor(
      std::make_shared<oatpp::web::server::interceptor::AllowOptionsGlobal>());
  handler_->addResponseInterceptor(
      std::make_shared<oatpp::web::server::interceptor::AllowCorsGlobal>(
          to_oatpp_string(origin)));
  return *this;
}

auto HttpServer::run() -> void {
  auto provider = oatpp::network::tcp::server::ConnectionProvider::createShared(
      {host_, port_, oatpp::network::Address::IP_4});
  server_ = oatpp::network::Server::createShared(provider, handler_);
  std::println("HTTP server listening on {}:{}", host_, port_);
  server_->run();
}

auto HttpServer::stop() -> void {
  if (server_) {
    server_->stop();
  }
}

auto HttpServer::text(Status status, std::string_view body)
    -> std::shared_ptr<Response> {
  return make_response(status, body, "text/plain");
}

auto HttpServer::json(Status status, std::string_view body)
    -> std::shared_ptr<Response> {
  return make_response(status, body, "application/json");
}

} // namespace common::http
