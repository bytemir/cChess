cmake_minimum_required(VERSION 3.10)
project(cChess C)

set(CMAKE_C_STANDARD 11)

find_package(SDL2 CONFIG REQUIRED)

file(GLOB SOURCES "src/*.c")
add_executable(cChess ${SOURCES})

target_link_libraries(cChess PRIVATE SDL2::SDL2 SDL2_image)

file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/assets/board.png DESTINATION ${CMAKE_CURRENT_BINARY_DIR})