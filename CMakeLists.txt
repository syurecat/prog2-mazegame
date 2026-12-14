cmake_minimum_required(VERSION 3.16)
project(prog2-maze_game VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
pkg_check_modules(SDL2_TTF REQUIRED IMPORTED_TARGET SDL2_ttf)

add_library(maze_game STATIC game.c)
target_include_directories(maze_game PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(maze00 main_sdl.c)
target_link_libraries(maze00 PRIVATE maze_game PkgConfig::SDL2 PkgConfig::SDL2_TTF)

add_custom_command(TARGET maze00 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:maze00>/assets"
    COMMENT "Copying assets")

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(maze_game PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(maze00 PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS maze00 RUNTIME DESTINATION ".")
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets" DESTINATION ".")
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/README.md" DESTINATION ".")

string(TOLOWER "${CMAKE_SYSTEM_NAME}" package_os)
set(CPACK_GENERATOR "TGZ")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}-alpha")
set(CPACK_PACKAGE_FILE_NAME
    "${PROJECT_NAME}-v${CPACK_PACKAGE_VERSION}-${package_os}-${CMAKE_SYSTEM_PROCESSOR}")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
include(CPack)