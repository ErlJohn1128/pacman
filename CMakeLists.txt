cmake_minimum_required(VERSION 3.22)

project(Pacman LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SFML 3 REQUIRED COMPONENTS Graphics Window System)

add_executable(Pacman main.cpp)
target_link_libraries(Pacman PRIVATE SFML::Graphics)

add_custom_command(TARGET Pacman POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/map.png"
        "$<TARGET_FILE_DIR:Pacman>/map.png"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/pacman-down"
        "$<TARGET_FILE_DIR:Pacman>/pacman-down"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/pacman-left"
        "$<TARGET_FILE_DIR:Pacman>/pacman-left"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/pacman-right"
        "$<TARGET_FILE_DIR:Pacman>/pacman-right"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/pacman-up"
        "$<TARGET_FILE_DIR:Pacman>/pacman-up"
    COMMAND_EXPAND_LISTS
)

add_custom_command(TARGET Pacman POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_RUNTIME_DLLS:Pacman>"
        "$<TARGET_FILE_DIR:Pacman>"
    COMMAND_EXPAND_LISTS
)
