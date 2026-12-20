project(common_config LANGUAGES CXX)

add_library(common_config STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/dotenv.cc
)
add_library(common::config ALIAS common_config)

target_include_directories(common_config PUBLIC
  ${CMAKE_SOURCE_DIR}/common
)
target_compile_features(common_config PUBLIC cxx_std_23)
