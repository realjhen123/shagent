cmake_minimum_required(VERSION 3.20)

project(shagent VERSION 1.0.0 LANGUAGES C)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
#set(CMAKE_BUILD_TYPE Debug)
add_compile_options(-Wall)
#add_compile_options(-Wextra)
#add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
#add_link_options(-fsanitize=address)

find_package(CURL REQUIRED)
find_package(json-c REQUIRED)
find_package(Threads REQUIRED)
#find_package(libuv REQUIRED)

add_library(buffer STATIC "src/buffer.c")
target_link_directories(buffer PUBLIC ${PROJECT_SOURCE_DIR}/include)

add_library(fs STATIC "src/fs.c")
target_link_directories(fs PUBLIC buffer)

add_library(net STATIC "src/net.c")
target_link_directories(net PUBLIC buffer)
target_link_libraries(net PUBLIC CURL::libcurl json-c::json-c buffer fs)

add_library(ctx STATIC "src/ctx.c")
target_link_directories(ctx PUBLIC net)
target_link_libraries(ctx PUBLIC json-c::json-c net)

add_library(ctx_t STATIC "src/ctx_t.c")
target_link_directories(ctx_t PUBLIC ctx_t)
target_link_libraries(ctx_t PUBLIC json-c::json-c ctx)

add_executable(shagent "src/main.c")
target_link_directories(shagent PUBLIC ctx_t)
target_link_libraries(shagent PRIVATE ctx_t)

