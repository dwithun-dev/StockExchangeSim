project(ioengine LANGUAGES CXX)

add_library(
  ioengine STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/ioengine.cc
)

add_library(ioengine::ioengine ALIAS ioengine)

target_include_directories(
  ioengine PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/common/ioengine
)

target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_23)
