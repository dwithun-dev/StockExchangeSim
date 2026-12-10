#include "server/http_server.hh"

int main() {
  using common::http::HttpServer;

  HttpServer app("0.0.0.0", 8000);
  app.enable_cors()
      .get("/", [](const auto &) {
        return HttpServer::text(HttpServer::Status::CODE_200,
                                "Hello from Broker Backend");
      });

  app.run();
  return 0;
}
