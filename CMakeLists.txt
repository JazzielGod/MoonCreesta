cmake_minimum_required(VERSION 3.17)
project(MoonCreesta)

set(CMAKE_CXX_STANDARD 14)

# raylib (ventana, graficos, teclado y audio) se descarga y compila junto con el juego.
include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
# GCC 15+ compila C en C23 por defecto, y raylib 5.5 todavia no lo soporta.
set(CMAKE_C_STANDARD 99)
FetchContent_Declare(raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz)
FetchContent_MakeAvailable(raylib)

# WIN32: ventana grafica sin consola detras.
add_executable(MoonCreesta WIN32 main.cpp)
target_link_libraries(MoonCreesta PRIVATE raylib)
if (MINGW)
    # El .exe no depende de DLLs de MinGW.
    target_link_options(MoonCreesta PRIVATE -static)
elseif (MSVC)
    target_link_options(MoonCreesta PRIVATE /ENTRY:mainCRTStartup)
endif()

# Los sprites viajan junto al .exe.
add_custom_command(TARGET MoonCreesta POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:MoonCreesta>/assets)
