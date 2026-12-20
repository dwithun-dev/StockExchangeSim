project(client LANGUAGES CXX)


find_package(libpqxx CONFIG REQUIRED)

add_library(${PROJECT_NAME} STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/marketclient.cc
  ${CMAKE_CURRENT_SOURCE_DIR}/database.cc
)

add_library(${PROJECT_NAME}::${PROJECT_NAME} ALIAS client)

target_include_directories(
  ${PROJECT_NAME} PUBLIC 
  ${CMAKE_CURRENT_SOURCE_DIR}/.. 
) 

target_link_libraries(${PROJECT_NAME} PUBLIC
  libpqxx::pqxx
)

target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_23)
