project(common_server LANGUAGES CXX)

find_package(oatpp CONFIG REQUIRED)

add_library(common_server STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/http_server.cc
)
add_library(common::server ALIAS common_server)

target_include_directories(common_server PUBLIC
  ${CMAKE_SOURCE_DIR}/common
)
target_link_libraries(common_server PUBLIC
  oatpp::oatpp
)
target_compile_features(common_server PUBLIC cxx_std_23)
