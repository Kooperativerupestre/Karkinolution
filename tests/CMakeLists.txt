find_package(GTest CONFIG REQUIRED)
include(GoogleTest)

# ---------------- opsiamethystos_tests ----------------

file(GLOB_RECURSE OPSIAMETHYSTOS_TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/opsiamethystos/*.cpp"
)

if (OPSIAMETHYSTOS_TEST_SOURCES)
    add_executable(opsiamethystos_tests
        ${OPSIAMETHYSTOS_TEST_SOURCES}
    )

    target_include_directories(opsiamethystos_tests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/opsiamethystos"
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_SOURCE_DIR}"
    )

    target_link_libraries(opsiamethystos_tests PRIVATE
        opsiamethystos
        GTest::gtest
    )

    gtest_discover_tests(opsiamethystos_tests
        PROPERTIES LABELS "opsiamethystos"
    )
endif ()

# ---------------- karkinolution_core_tests ----------------

file(GLOB_RECURSE KARKINOLUTION_CORE_TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/karkinolution_core/*.cpp"
)

if (KARKINOLUTION_CORE_TEST_SOURCES)
    add_executable(karkinolution_core_tests
        ${KARKINOLUTION_CORE_TEST_SOURCES}
    )

    target_include_directories(karkinolution_core_tests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/karkinolution_core"
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_SOURCE_DIR}"
    )

    target_link_libraries(karkinolution_core_tests PRIVATE
        karkinolution_core
        GTest::gtest
    )

    gtest_discover_tests(karkinolution_core_tests
        PROPERTIES LABELS "karkinolution_core"
    )
endif ()

# ---------------- kshared_tests ----------------

file(GLOB_RECURSE KSHARED_TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/kshared/*.cpp"
)

if (KSHARED_TEST_SOURCES)
    add_executable(kshared_tests
        ${KSHARED_TEST_SOURCES}
    )

    target_include_directories(kshared_tests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/kshared"
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_SOURCE_DIR}"
    )

    target_link_libraries(kshared_tests PRIVATE
        kshared
        GTest::gtest
    )

    gtest_discover_tests(kshared_tests
        PROPERTIES LABELS "kshared"
    )
endif ()

# ---------------- kloggin_lifecycle ----------------

# Deliberately NOT a gtest binary, and the only test that never calls any shutdown().
#
# Regression test for a data race that only appears when the process exits while the log worker
# thread is still writing: libc++'s internal osyncstream registry is a function-local static, so it is
# destroyed during static destruction before ~Logger joins the worker. The gtest mains hide this
# (they call shutdown() explicitly, and gtest_discover_tests exits too quickly to be a reliable
# trigger), so this binary logs a burst of messages and returns immediately.
#
# It relies on ThreadSanitizer's non-zero exit code to fail, so it is only registered when
# SANITIZER=thread: without TSan the race is silent and the test would always pass.

if (SANITIZER STREQUAL "thread")
    file(GLOB_RECURSE KLOGGIN_LIFECYCLE_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/kloggin_lifecycle/*.cpp"
    )

    if (KLOGGIN_LIFECYCLE_SOURCES)
        add_executable(kloggin_lifecycle
            ${KLOGGIN_LIFECYCLE_SOURCES}
        )

        target_include_directories(kloggin_lifecycle PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/kloggin_lifecycle"
            "${CMAKE_CURRENT_SOURCE_DIR}"
            "${CMAKE_SOURCE_DIR}"
        )

        target_link_libraries(kloggin_lifecycle PRIVATE
            kshared
        )

        add_test(NAME kloggin_lifecycle COMMAND kloggin_lifecycle)

        set_tests_properties(kloggin_lifecycle PROPERTIES LABELS "kshared")
    endif ()
endif ()

# ---------------- karkinolution_app_tests ----------------

if (KARKINOLUTION_BUILD_APP)
    file(GLOB_RECURSE APP_TEST_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/app/*.cpp"
    )

    if (APP_TEST_SOURCES)
        add_executable(karkinolution_app_tests
            ${APP_TEST_SOURCES}
        )

        target_include_directories(karkinolution_app_tests PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/app"
            "${CMAKE_CURRENT_SOURCE_DIR}"
            "${CMAKE_SOURCE_DIR}"
        )

        target_link_libraries(karkinolution_app_tests PRIVATE
            karkinolution_app_lib
            GTest::gtest
        )

        gtest_discover_tests(karkinolution_app_tests
            PROPERTIES LABELS "app"
        )
    endif ()
endif ()