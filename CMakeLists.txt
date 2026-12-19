cmake_minimum_required(VERSION 3.28)

project(Karkinolution LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

if (WIN32)
    # Pin minimum supported Windows version to Windows 10 22H2 (build 19045).
    # _WIN32_WINNT / WINVER = 0x0A00 (Windows 10); NTDDI_VERSION = 0x0A00000A (NTDDI_WIN10_FE, 1904x servicing branch).
    add_compile_definitions(
        _WIN32_WINNT=0x0A00
        WINVER=0x0A00
        NTDDI_VERSION=0x0A00000A
    )
endif ()

set(SANITIZER "" CACHE STRING "Sanitizer to enable: address | thread | (empty = none)")
set_property(CACHE SANITIZER PROPERTY STRINGS "" address thread)

option(ENABLE_ASAN "Shortcut for -DSANITIZER=address" OFF)

if (ENABLE_ASAN AND SANITIZER STREQUAL "")
    set(SANITIZER "address")
endif ()

option(KARKINOLUTION_BUILD_APP "Build karkinolution_app target" OFF)

enable_testing()

# ---------------- Dependencies ----------------

find_package(FastNoise2 CONFIG REQUIRED)
find_package(asio CONFIG REQUIRED)
find_package(magic_enum CONFIG REQUIRED)
find_package(raylib CONFIG REQUIRED)

# ---------------- Sanitizers ----------------

if (MSVC)
    set(_san_address_flags /fsanitize=address)
    set(_san_frame_flags)
else ()
    set(_san_address_flags -fsanitize=address,undefined)
    set(_san_thread_flags -fsanitize=thread)
    set(_san_frame_flags -fno-omit-frame-pointer -g)
endif ()

if (SANITIZER STREQUAL "address")
    set(_san_flags ${_san_address_flags})
elseif (SANITIZER STREQUAL "thread")
    if (MSVC)
        message(FATAL_ERROR "SANITIZER=thread is not supported by MSVC")
    endif ()
    set(_san_flags ${_san_thread_flags})
elseif (NOT SANITIZER STREQUAL "")
    message(FATAL_ERROR "SANITIZER must be 'address', 'thread' or empty (got '${SANITIZER}')")
endif ()

if (DEFINED _san_flags)
    message(STATUS "Sanitizer enabled: ${SANITIZER}")
    add_compile_options(${_san_flags} ${_san_frame_flags})

    if (MSVC)
        # The MSVC runtime checks cannot be combined with AddressSanitizer, and the STL ASan
        # annotations make objects built with it fail to link against libraries built without it.
        foreach (_lang C CXX)
            string(REGEX REPLACE "/RTC[1csu]+" "" CMAKE_${_lang}_FLAGS_DEBUG "${CMAKE_${_lang}_FLAGS_DEBUG}")
        endforeach ()
        add_compile_definitions(
            _DISABLE_VECTOR_ANNOTATION
            _DISABLE_STRING_ANNOTATION
            _DISABLE_OPTIONAL_ANNOTATION
        )
    else ()
        add_link_options(${_san_flags})
    endif ()
endif ()

# ---------------- Shared library ----------------

file(GLOB_RECURSE KARKINOLUTION_SHARED_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/shared/*.cpp"
)

add_library(kshared)

set_target_properties(kshared PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)

target_sources(kshared
    PRIVATE
        ${KARKINOLUTION_SHARED_SOURCES}
)

target_include_directories(kshared PUBLIC
    "${CMAKE_SOURCE_DIR}"
)

target_link_libraries(kshared
    PUBLIC
        magic_enum::magic_enum
)

# ---------------- Opsiamethystos library ----------------

file(GLOB_RECURSE OPSIAMETHYSTOS_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/opsiamethystos/*.cpp"
)

add_library(opsiamethystos)

set_target_properties(opsiamethystos PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)

target_sources(opsiamethystos
    PRIVATE
        ${OPSIAMETHYSTOS_SOURCES}
)

target_include_directories(opsiamethystos PUBLIC
    "${CMAKE_SOURCE_DIR}"
)

target_link_libraries(opsiamethystos
    PUBLIC
        kshared
    PRIVATE
        raylib
)

# ---------------- Library ----------------

file(GLOB_RECURSE KARKINOLUTION_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/karkinolution/*.cpp"
)

list(FILTER KARKINOLUTION_SOURCES EXCLUDE REGEX ".*/karkinolution/(server|client)\\.cpp$")

add_library(karkinolution_core)

set_target_properties(karkinolution_core PROPERTIES
    POSITION_INDEPENDENT_CODE ON
)

target_sources(karkinolution_core
    PRIVATE
        ${KARKINOLUTION_SOURCES}
)

target_include_directories(karkinolution_core PUBLIC
    "${CMAKE_SOURCE_DIR}"
)

target_link_libraries(karkinolution_core
    PUBLIC
        FastNoise2::FastNoise
        asio::asio
        magic_enum::magic_enum
        kshared
)

# ---------------- Server executable ----------------

add_executable(karkinolution_server karkinolution/server.cpp)

target_link_libraries(karkinolution_server PRIVATE
    karkinolution_core
    kshared
)

# ---------------- Client executable ----------------

add_executable(karkinolution_client karkinolution/client.cpp)

target_link_libraries(karkinolution_client PRIVATE
    karkinolution_core
    kshared
)

# ---------------- Application library and executable ----------------

if (KARKINOLUTION_BUILD_APP)
    file(GLOB_RECURSE KARKINOLUTION_APP_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_SOURCE_DIR}/app/*.cpp"
    )

    list(FILTER KARKINOLUTION_APP_SOURCES EXCLUDE REGEX ".*/main.cpp$")

    add_library(karkinolution_app_lib)

    set_target_properties(karkinolution_app_lib PROPERTIES
        POSITION_INDEPENDENT_CODE ON
    )

    target_sources(karkinolution_app_lib
        PRIVATE
            ${KARKINOLUTION_APP_SOURCES}
    )

    target_include_directories(karkinolution_app_lib PUBLIC
        "${CMAKE_SOURCE_DIR}"
    )

    target_link_libraries(karkinolution_app_lib
        PUBLIC
            karkinolution_core
            opsiamethystos
    )

    add_executable(karkinolution_app app/main.cpp)

    target_link_libraries(karkinolution_app PRIVATE
        karkinolution_app_lib
    )

    add_executable(karkinolution_standalone app/standalone/main.cpp)

    target_link_libraries(karkinolution_standalone PRIVATE
        karkinolution_app_lib
    )

# We should bundle the font with the executable so that the standalone executable,
# or any other executable that uses app_lib, can locate it without errors
# (users won't necessarily download the font into the same directory as the executable).

    add_custom_command(TARGET karkinolution_app POST_BUILD
                        COMMAND ${CMAKE_COMMAND} -E copy_directory
                        "${CMAKE_SOURCE_DIR}/assets"
                        "$<TARGET_FILE_DIR:karkinolution_app>/assets"
                        )

    add_custom_command(TARGET karkinolution_standalone POST_BUILD
                        COMMAND ${CMAKE_COMMAND} -E copy_directory
                        "${CMAKE_SOURCE_DIR}/assets"
                        "$<TARGET_FILE_DIR:karkinolution_standalone>/assets"
                        )

    option(KARKINOLUTION_STATIC_RUNTIME "Link the C++ runtime statically (for distribution)" OFF)

    if (KARKINOLUTION_STATIC_RUNTIME AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        foreach (target karkinolution_app karkinolution_standalone)
            target_link_options(${target} PRIVATE -static-libstdc++ -static-libgcc)
        endforeach()
    endif()

endif ()

# ---------------- Tests ----------------

add_subdirectory(tests)
