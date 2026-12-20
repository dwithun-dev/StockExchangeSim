project(BrokerFront LANGUAGES CXX)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)

add_executable(
  ${PROJECT_NAME}
  ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cc
)

target_link_libraries(
  ${PROJECT_NAME} PRIVATE
  common::server
  client::client
)

