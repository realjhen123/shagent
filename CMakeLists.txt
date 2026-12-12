cmake_minimum_required(VERSION 3.20)

project(shagent VERSION 1.0.0 LANGUAGES C)
project(buffer VERSION 1.0.0 LANGUAGES C)

find_package(CURL REQUIRED)
find_package(json-c REQUIRED)
find_package(Threads REQUIRED)
find_package(libuv REQUIRED)
add_library(buffer "src/buffer.c")
add_executable(shagent "src/main.c")
target_link_libraries(shagent CURL::libcurl json-c::json-c Threads::Threads
    $<IF:$<TARGET_EXISTS:libuv::uv_a>,libuv::uv_a,libuv::uv> buffer
)

