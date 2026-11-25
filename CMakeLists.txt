cmake_minimum_required(VERSION 3.24)

if (POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

if (NOT DEFINED CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 20)
endif()

set(CMAKE_CXX_EXTENSIONS ON)

project(taller_tp
    VERSION 1.0
    HOMEPAGE_URL "https://github.com/URL-HERE"
    LANGUAGES CXX
    )

option(TALLER_TESTS "Enable / disable tests." ON)
option(TALLER_CLIENT "Enable / disable client program." ON)
option(TALLER_SERVER "Enable / disable server program." ON)
option(TALLER_EDITOR "Enable / disable editor program." ON)
option(TALLER_MAKE_WARNINGS_AS_ERRORS "Enable / disable warnings as errors." ON)

# Nombre del TP: es la carpeta de instalación de los assets
# (~/.local/share/<GAME_NAME>/) y de la configuración (~/.config/<GAME_NAME>/).
set(GAME_NAME "stardew-taller")
set(GAME_DATA_DIR "$ENV{HOME}/.local/share/${GAME_NAME}")
set(GAME_CONFIG_DIR "$ENV{HOME}/.config/${GAME_NAME}")

message(CMAKE_CXX_COMPILER_ID="${CMAKE_CXX_COMPILER_ID}")

# Define target: lib common between client, server and editor programs
# HEY TODO XXX: change the name to something that you like
add_library(taller_common STATIC)

# add the source files that make the lib
# HEY!! TODO XXX: add more subfolders here
add_subdirectory(common/)


# set compiler warnings to the targets
include(cmake/CompilerWarnings.cmake)
set_project_warnings(taller_common ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)

# Say where the headers will be found required by library target
# Make this PUBLIC so any dependant linking lib will inherit this
# location (so our dependants will not have to explicitly request this)
target_include_directories(taller_common PUBLIC .)

# Dónde se buscan los assets (ver common/resources_path.h): instalados en
# ~/.local/share/<GAME_NAME>/ o, si no, en assets/ del repo. Lo usan el
# cliente y el editor.
target_compile_definitions(taller_common PRIVATE
    GAME_NAME="${GAME_NAME}"
    DEV_ASSETS_DIR="${CMAKE_SOURCE_DIR}/assets/"
    DEV_CONFIG_DIR="${CMAKE_SOURCE_DIR}/config/")

# `make install` (o `cmake --install build`) copia los assets a
# ~/.local/share/<GAME_NAME>/, sin los archivos que no son assets del juego.
install(DIRECTORY ${CMAKE_SOURCE_DIR}/assets/ DESTINATION ${GAME_DATA_DIR}
    PATTERN ".DS_Store" EXCLUDE
    PATTERN "*.psd" EXCLUDE)
# Y los archivos de configuración iniciales (.toml) a ~/.config/<GAME_NAME>/.
install(DIRECTORY ${CMAKE_SOURCE_DIR}/config/ DESTINATION ${GAME_CONFIG_DIR})

find_package(Threads REQUIRED)

include(FetchContent)
FetchContent_Declare(
    json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)
FetchContent_MakeAvailable(json)

# toml++: lee los archivos de configuración (.toml), como pide el enunciado.
# Es solo headers.
FetchContent_Declare(
    tomlplusplus
    URL https://github.com/marzer/tomlplusplus/archive/refs/tags/v3.4.0.tar.gz
)
FetchContent_MakeAvailable(tomlplusplus)
# Sus headers como de sistema: que sus warnings no corten la compilación (-Werror).
get_target_property(TOMLPP_INCLUDES tomlplusplus_tomlplusplus INTERFACE_INCLUDE_DIRECTORIES)
set_target_properties(tomlplusplus_tomlplusplus PROPERTIES
    INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${TOMLPP_INCLUDES}")

target_link_libraries(taller_common PUBLIC Threads::Threads nlohmann_json::nlohmann_json
    tomlplusplus::tomlplusplus)
# HEY!! TODO XXX: you need to install some runtime and dev libraries *before*
# compiling the client/editor code.
#
# In xubuntu 24.04 these are:
#
# sudo apt-get install libopus-dev libopusfile-dev libxmp-dev libfluidsynth-dev fluidsynth libwavpack1 libwavpack-dev libfreetype-dev wavpack
#

# Install libSDL2 and libSDL2pp (for client or editor)
# HEY!! TODO XXX: add more dependendies (either for client, server or editor)
if(TALLER_CLIENT)
    include(FetchContent)
    FetchContent_Declare(
        SDL2
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-2.30.8
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
        SDL2_image
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
        GIT_TAG release-2.8.2
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
        SDL2_mixer
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git
        GIT_TAG release-2.8.0
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
        SDL2_ttf
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
        GIT_TAG release-2.22.0
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
        OVERRIDE_FIND_PACKAGE
    )

    FetchContent_Declare(
        libSDL2pp
        OVERRIDE_FIND_PACKAGE
        URL https://github.com/libSDL2pp/libSDL2pp/archive/cc198c9a5657048bee67ece82de620b2d5661084.zip
    )

    # SDL2pp, incluido como subproyecto, no activa por su cuenta el soporte de
    # SDL_image, SDL_ttf ni SDL_mixer: hay que pedirlo desde acá. Sin SDL_image
    # no existe SDL2pp::Texture(renderer, "archivo.png"), con el que el cliente
    # carga los sprites.
    set(SDL2PP_WITH_IMAGE ON)
    set(SDL2PP_WITH_TTF ON)
    set(SDL2PP_WITH_MIXER ON)

    FetchContent_MakeAvailable(SDL2 SDL2_image SDL2_mixer SDL2_ttf libSDL2pp)
endif()

# Program section
# ---------------
if(TALLER_CLIENT)
    # HEY!! TODO XXX: Change the name of the executable to the one you like!
    add_executable(taller_client)
 
    # Make them depend on taller_common lib
    add_dependencies(taller_client taller_common SDL2pp::SDL2pp)
 
    # Add source files and enable warnings
    # HEY!! TODO XXX: add more subfolders here
    add_subdirectory(client)
 
    set_project_warnings(taller_client ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)
    # Qt: Qt6 (Ubuntu 24.04) o, si no está, Qt5 (Ubuntu más viejo).
    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
    # AUTOMOC: autoconexión de slots on_<objeto>_<signal>() (ver ej-automoc).
    # AUTOUIC: corre uic sobre client/lobby/windows/ui/*.ui y genera los ui_*.h
    set_target_properties(taller_client PROPERTIES
        AUTOMOC ON
        AUTOUIC ON
        AUTOUIC_SEARCH_PATHS ${CMAKE_SOURCE_DIR}/client/lobby/windows/ui)
    # add libSDL2pp's headers
    target_include_directories(taller_client PRIVATE ${libSDL2pp_SOURCE_DIR})
 
    # Link the taller_common lib target
    target_link_libraries(taller_client taller_common SDL2pp::SDL2pp Qt${QT_VERSION_MAJOR}::Widgets)
endif()

if(TALLER_SERVER)
    # HEY!! TODO XXX: Change the name of the executable to the one you like!
    add_executable(taller_server
            server/persistance/donation_set_save_data.h
            server/persistance/combat_progress_save_data.h
            server/game_logic/community_center/community_set_type.h
            server/persistance/community_center_save_data.h
            server/persistance/donation_set_serialize.cpp
            server/persistance/donation_set_serialize.h
            server/persistance/combat_progress_serialize.cpp
            server/persistance/combat_progress_serialize.h
            server/persistance/community_center_serialize.cpp
            server/persistance/community_center_serialize.h
            server/persistance/animal_save_data.h
            server/persistance/animal_serialize.cpp
            server/persistance/animal_serialize.h)

    # Make them depend on taller_common lib
    add_dependencies(taller_server taller_common)

    # Add source files and enable warnings
    # HEY!! TODO XXX: add more subfolders here
    add_subdirectory(server)

    set_project_warnings(taller_server ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)

    # Link the taller_common lib target
    target_link_libraries(taller_server taller_common)
endif()

if(TALLER_EDITOR)
    # HEY!! TODO XXX: Change the name of the executable to the one you like!
    add_executable(taller_editor)

    # Make them depend on taller_common lib
    add_dependencies(taller_editor taller_common)

    # Add source files and enable warnings
    # HEY!! TODO XXX: add more subfolders here
    add_subdirectory(editor)

    set_project_warnings(taller_editor ${TALLER_MAKE_WARNINGS_AS_ERRORS} FALSE)

    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)

    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

    set_target_properties(taller_editor PROPERTIES
        AUTOMOC ON
        AUTOUIC ON
        AUTOUIC_SEARCH_PATHS ${CMAKE_SOURCE_DIR}/editor/ui)

    # Link the taller_common lib target
    target_link_libraries(taller_editor taller_common Qt${QT_VERSION_MAJOR}::Widgets)
endif()


# Testing section
# ---------------

if(TALLER_TESTS)
    # Let's use google test
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
    )

    # For Windows: Prevent overriding the parent project's compiler/linker settings
    # (borrowed from https://google.github.io/googletest/quickstart-cmake.html)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
    include(GoogleTest)

    # target for testing
    # HEY!! TODO XXX: Change the name of the executable to the one you like!
    add_executable(taller_tests)

    # HEY!! TODO XXX: I'm assuming that the code under testing is in taller_common
    # Change this if you have to.
    add_dependencies(taller_tests taller_common)

    # Say where to find the xoz headers
    # HEY!! TODO XXX: add more subfolders here
    target_include_directories(taller_tests PUBLIC .)

    # Add the source files to the taller_tests target
    # HEY!! TODO XXX: add more subfolders here
    add_subdirectory(tests/)

    # Set the compiler warnings to the tests target (but be a little lesser strict)
    set_project_warnings(taller_tests ${TALLER_MAKE_WARNINGS_AS_ERRORS} TRUE)

    # Say where googletest headers can be found
    target_include_directories(taller_tests
        PUBLIC
        ${gtest_SOURCE_DIR}/include
        ${gmock_SOURCE_DIR}/include
        )

    # HEY!! TODO XXX: I'm assuming that the code under testing is in taller_common
    # Change this if you have to.
    target_link_libraries(taller_tests
        taller_common
        GTest::gtest_main
    )

    # Los tests leen los .toml iniciales del repo (no los instalados en ~/.config).
    target_compile_definitions(taller_tests PRIVATE
        REPO_CONFIG_DIR="${CMAKE_SOURCE_DIR}/config/")
endif()
