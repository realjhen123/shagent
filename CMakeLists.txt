cmake_minimum_required(VERSION 3.20)

project(shagent VERSION 1.0.0 LANGUAGES C)
project(uvtest VERSION 1.0.0 LANGUAGES C)

find_package(CURL REQUIRED)
find_package(json-c REQUIRED)
find_package(Threads REQUIRED)
find_package(libuv REQUIRED)
add_executable(shagent "src/test/restest.c" "src/main.c")
target_link_libraries(shagent CURL::libcurl json-c::json-c Threads::Threads
    $<IF:$<TARGET_EXISTS:libuv::uv_a>,libuv::uv_a,libuv::uv>
)

add_executable(uvtest "src/test/uvtest.c" "src/uvtest.c")
target_link_libraries(uvtest CURL::libcurl json-c::json-c Threads::Threads
    $<IF:$<TARGET_EXISTS:libuv::uv_a>,libuv::uv_a,libuv::uv>
)