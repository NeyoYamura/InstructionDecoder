cmake_minimum_required(VERSION 4.2.3)

project(decoder LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED TRUE)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(${PROJECT_NAME} decoder.c)
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpointer-arith)

file(GLOB SRC_FILES CONFIGURE_DEPENDS "src/*.c" "src/*.h")
add_library(source STATIC ${SRC_FILES})
target_include_directories(source PUBLIC src)
target_link_libraries(${PROJECT_NAME} source)
