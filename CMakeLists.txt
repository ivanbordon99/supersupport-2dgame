cmake_minimum_required(VERSION 3.20)
project(pixel_support_desk LANGUAGES CXX)

# EN: Prefer C++26 when supported by the toolchain, falling back to C++23 cleanly on MSVC/MinGW
# ES: Usa C++26 cuando el compilador lo soporta, con respaldo limpio a C++23 en MSVC/MinGW
if(MSVC)
    set(CMAKE_CXX_STANDARD 23)
else()
    set(CMAKE_CXX_STANDARD 23)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(WITH_LLAMA "Enable local llama.cpp customer AI backend" OFF)

set(CORE_SOURCES
    src/PlatformGL.cpp
    src/RuntimeLogger.cpp
    src/RoomLayoutEngine.cpp
    src/PixelCanvas.cpp
    src/PixelSprites.cpp
    src/IsoSpriteBatch.cpp
    src/Camera2D.cpp
    src/MapEngine.cpp
    src/CaseGenerator.cpp
    src/CustomerAI.cpp
    src/DialogueEngine.cpp
    src/PhoneAudio.cpp
    src/SaveSystem.cpp
    src/SupportGame.cpp
    src/GameRenderer.cpp
)

set(APP_SOURCES
    ${CORE_SOURCES}
    src/PaletteShader.cpp
    src/WindowX11GL.cpp
    src/main.cpp
)

add_executable(pixel_support_desk ${APP_SOURCES})
target_include_directories(pixel_support_desk PRIVATE include)
target_include_directories(pixel_support_desk SYSTEM PRIVATE third_party/stb)

if(WIN32)
    # EN: Link standard Win32 OpenGL, windowing, and multimedia audio libraries (no external DLLs needed)
    # ES: Enlaza librerías estándar Win32 de OpenGL, ventana y audio multimedia (sin DLLs externas)
    target_link_libraries(pixel_support_desk PRIVATE opengl32 gdi32 user32 winmm)
    if(MSVC)
        target_compile_options(pixel_support_desk PRIVATE /W4 /utf-8)
        set_target_properties(pixel_support_desk PROPERTIES WIN32_EXECUTABLE TRUE)
        # EN: Keep main() as entry point even when WIN32_EXECUTABLE is enabled
        # ES: Mantiene main() como punto de entrada incluso con WIN32_EXECUTABLE activo
        target_link_options(pixel_support_desk PRIVATE /ENTRY:mainCRTStartup)
    else()
        target_compile_options(pixel_support_desk PRIVATE -Wall -Wextra -Wpedantic)
        target_link_options(pixel_support_desk PRIVATE -mwindows -static-libgcc -static-libstdc++)
    endif()
else()
    find_package(X11 REQUIRED)
    find_package(OpenGL REQUIRED)
    find_package(ZLIB REQUIRED)
    find_package(Threads REQUIRED)
    target_link_libraries(pixel_support_desk PRIVATE X11::X11 OpenGL::GL ZLIB::ZLIB Threads::Threads)
    target_compile_options(pixel_support_desk PRIVATE -Wall -Wextra -Wpedantic)
endif()

# EN: Copy assets next to the executable so the game finds sprites/maps when launched from build output
# ES: Copia los assets junto al ejecutable para que el juego encuentre sprites/mapas al iniciarse
add_custom_command(TARGET pixel_support_desk POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:pixel_support_desk>/assets"
)

set(BUILDER_SOURCES
    ${CORE_SOURCES}
    src/PaletteShader.cpp
    src/WindowX11GL.cpp
    src/builder_main.cpp
)

add_executable(place_builder ${BUILDER_SOURCES})
target_include_directories(place_builder PRIVATE include)
target_include_directories(place_builder SYSTEM PRIVATE third_party/stb)

if(WIN32)
    target_link_libraries(place_builder PRIVATE opengl32 gdi32 user32 winmm)
    if(MSVC)
        target_compile_options(place_builder PRIVATE /W4 /utf-8)
        set_target_properties(place_builder PROPERTIES WIN32_EXECUTABLE TRUE)
        target_link_options(place_builder PRIVATE /ENTRY:mainCRTStartup)
    else()
        target_compile_options(place_builder PRIVATE -Wall -Wextra -Wpedantic)
        target_link_options(place_builder PRIVATE -mwindows -static-libgcc -static-libstdc++)
    endif()
else()
    target_link_libraries(place_builder PRIVATE X11::X11 OpenGL::GL ZLIB::ZLIB Threads::Threads)
    target_compile_options(place_builder PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_custom_command(TARGET place_builder POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:place_builder>/assets"
)

enable_testing()
add_executable(test_suite ${CORE_SOURCES} tests/test_game.cpp)
target_include_directories(test_suite PRIVATE include)
target_include_directories(test_suite SYSTEM PRIVATE third_party/stb)
if(WIN32)
    target_link_libraries(test_suite PRIVATE opengl32 gdi32 user32 winmm)
    if(MSVC)
        target_compile_options(test_suite PRIVATE /W4 /utf-8)
    endif()
else()
    target_link_libraries(test_suite PRIVATE OpenGL::GL ZLIB::ZLIB Threads::Threads)
endif()
add_test(NAME pixel_support_desk_tests COMMAND test_suite WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
