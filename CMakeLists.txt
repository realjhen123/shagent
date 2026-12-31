cmake_minimum_required(VERSION 3.20)

project(shagent VERSION 1.0.0 LANGUAGES C)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
#set(CMAKE_BUILD_TYPE Debug)
add_compile_options(-Wall)
add_compile_options(-Wextra)
#add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
#add_link_options(-fsanitize=address)

find_package(CURL REQUIRED)
find_package(json-c REQUIRED)
find_library(READLINE_LIBRARY NAMES readline REQUIRED)
#find_package(Threads REQUIRED)
#find_package(libuv REQUIRED)

add_library(buffer "src/buffer.c")
target_include_directories(buffer PUBLIC ${PROJECT_SOURCE_DIR}/include)

add_library(fs STATIC "src/fs.c")
target_include_directories(fs PUBLIC ${PROJECT_SOURCE_DIR}/include)

add_library(ui STATIC "src/ui.c")
target_include_directories(ui PUBLIC ${PROJECT_SOURCE_DIR}/include)

add_library(skill STATIC "src/skill.c")
target_include_directories(skill PUBLIC ${PROJECT_SOURCE_DIR}/include)

add_library(net STATIC "src/net.c")
target_include_directories(net PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(net PUBLIC CURL::libcurl json-c::json-c buffer fs ui)

add_library(ctx STATIC "src/ctx.c")
target_include_directories(ctx PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(ctx PUBLIC json-c::json-c net)

add_library(ctx_t STATIC "src/ctx_t.c")
target_include_directories(ctx_t PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(ctx_t PUBLIC json-c::json-c ctx skill)

add_executable(shagent "src/main.c")
target_include_directories(shagent PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(shagent PRIVATE ctx_t ${READLINE_LIBRARY})

add_executable(example_hello "example/example_hello.c")
target_include_directories(example_hello PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(example_hello PRIVATE ctx_t)

add_executable(example_skill "example/example_skill.c")
target_include_directories(example_skill PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(example_skill PRIVATE ctx_t skill)
