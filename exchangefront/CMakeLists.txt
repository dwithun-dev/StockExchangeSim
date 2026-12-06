project(ExchangeSimulation LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

enable_testing()

find_package(GTest CONFIG REQUIRED)
# find_package(ioengine REQUIRED)
# find_package(Threads REQUIRED)


set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)

if(NOT EXISTS "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
  file(MAKE_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})
endif()

# set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(${PROJECT_NAME} 
  ${CMAKE_CURRENT_SOURCE_DIR}/src/server/server.cc
  ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cc
)
target_link_libraries(
  ${PROJECT_NAME} PRIVATE
  Threads::Threads
  GTest::gtest
  GTest::gtest_main
  ioengine::ioengine
)


 # include(GoogleTest)
 # gtest_discover_tests(unit_tests)
