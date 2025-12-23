cmake_minimum_required(VERSION 3.16)
project(mmo_login)

set(CMAKE_CXX_STANDARD 17)

set(CMAKE_TOOLCHAIN_FILE "C:/vcpkg/scripts/buildsystems/vcpkg.cmake")

add_executable(mmo_login main.cpp)

find_package(Drogon REQUIRED)
target_link_libraries(mmo_login PRIVATE Drogon::Drogon)

file(COPY views DESTINATION ${CMAKE_CURRENT_BINARY_DIR})