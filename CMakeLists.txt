cmake_minimum_required(VERSION 3.16)
project(CoreDumpPFE VERSION 2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

set(COREDUMP_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/inc")
if(NOT EXISTS "${COREDUMP_INCLUDE_DIR}")
    set(COREDUMP_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")
endif()

function(configure_platform_target target_name)
    target_include_directories(${target_name} PRIVATE ${COREDUMP_INCLUDE_DIR})
    target_compile_options(${target_name} PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:/W4>
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
    )

    if(WIN32)
        target_compile_definitions(${target_name} PRIVATE PLATFORM_WINDOWS _CRT_SECURE_NO_WARNINGS)
    elseif(UNIX AND NOT APPLE)
        target_compile_definitions(${target_name} PRIVATE PLATFORM_LINUX)
        target_link_libraries(${target_name} PRIVATE pthread dl)
        target_compile_options(${target_name} PRIVATE
            $<$<CONFIG:Debug>:-g -O0 -rdynamic>
            $<$<CONFIG:Release>:-O2>
        )
    else()
        message(FATAL_ERROR "Unsupported platform. Only Windows and Linux are supported.")
    endif()
endfunction()

set(COREDUMP_HEADERS_AVAILABLE TRUE)
foreach(_hdr CoreDump.hpp SystemMetrics.hpp Platform.hpp)
    if(NOT EXISTS "${COREDUMP_INCLUDE_DIR}/${_hdr}")
        set(COREDUMP_HEADERS_AVAILABLE FALSE)
    endif()
endforeach()

if(COREDUMP_HEADERS_AVAILABLE)
    add_library(coredump_core STATIC
        src/CoreDump.cpp
        src/SystemMetrics.cpp
    )
    target_include_directories(coredump_core PUBLIC ${COREDUMP_INCLUDE_DIR})
    configure_platform_target(coredump_core)

    add_executable(CoreDumpApp
        src/main.cpp
        #test/test_crash_simulator.cpp
    )
    target_link_libraries(CoreDumpApp PRIVATE coredump_core)
    configure_platform_target(CoreDumpApp)
else()
    message(WARNING "Core dump headers not found in ${COREDUMP_INCLUDE_DIR}. Skipping coredump_core/CoreDumpApp targets.")
endif()

# add_executable(test_crash_simulator
#     test/test_crash_simulator_main.cpp
#     test/test_crash_simulator.cpp
# )
# target_link_libraries(test_crash_simulator PRIVATE coredump_core)
# configure_platform_target(test_crash_simulator)

# add_executable(test_crash_analyzer test/test_crash_analyzer.cpp)
# configure_platform_target(test_crash_analyzer)

# add_executable(test_artificial_crash test/test_artificial_crash.cpp)
# target_link_libraries(test_artificial_crash PRIVATE coredump_core)
# configure_platform_target(test_artificial_crash)
# # Ajouter après les autres add_executable

add_executable(test_crash_csv_analyzer
    test/test_crash_csv_analyzer.cpp
)


target_include_directories(test_crash_csv_analyzer PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

# Compiler en C++17
set_target_properties(test_crash_csv_analyzer PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)

if(TARGET CoreDumpApp)
    add_test(NAME cpp_coredump_auto_test COMMAND CoreDumpApp)
endif()

if(TARGET test_crash_csv_analyzer)
    add_test(NAME cpp_crash_csv_analyzer_auto COMMAND test_crash_csv_analyzer)
endif()

option(ENABLE_HARD_FAULT_TEST "Trigger divide-by-zero instead of SIGABRT" OFF)
if(ENABLE_HARD_FAULT_TEST AND TARGET CoreDumpApp)
    target_compile_definitions(CoreDumpApp PRIVATE HARD_FAULT_TEST)
endif()
if(ENABLE_HARD_FAULT_TEST AND TARGET test_crash_simulator)
    target_compile_definitions(test_crash_simulator PRIVATE HARD_FAULT_TEST)
endif()

if(TARGET test_crash_simulator)
    add_test(NAME cpp_test_crash_simulator COMMAND test_crash_simulator --test safe)
endif()
if(TARGET test_crash_analyzer)
    add_test(NAME cpp_test_crash_analyzer COMMAND test_crash_analyzer)
endif()
if(TARGET test_artificial_crash)
    add_test(NAME cpp_test_artificial_export COMMAND test_artificial_crash)
endif()
