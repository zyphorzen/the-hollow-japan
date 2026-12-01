cmake_minimum_required(VERSION 3.28)

project(
    TheHollowJapan
    VERSION 0.1.0
    DESCRIPTION "A Japanese fantasy open-world RPG"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(THJ_BUILD_TESTS "Build automated tests" ON)

function(thj_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE
            /W4
            /permissive-
        )
    else()
        target_compile_options(${target} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
        )
    endif()
endfunction()

option(
    THJ_ENABLE_SANITIZERS
    "Enable AddressSanitizer and UndefinedBehaviorSanitizer"
    OFF
)

option(
    THJ_BUILD_BENCHMARKS
    "Build engine performance benchmarks"
    OFF
)

if(THJ_ENABLE_SANITIZERS)
    if(
        CMAKE_SYSTEM_NAME STREQUAL "Linux"
        AND CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang)$"
    )
        add_compile_options(
            -fsanitize=address,undefined
            -fno-sanitize-recover=all
            -fno-omit-frame-pointer
            -g
        )

        add_link_options(
            -fsanitize=address,undefined
        )

        message(
            STATUS
            "The Hollow Japan: ASan and UBSan enabled"
        )
    else()
        message(
            FATAL_ERROR
            "THJ_ENABLE_SANITIZERS requires GCC or Clang on Linux"
        )
    endif()
endif()

find_package(SDL3 CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)

add_library(thj_core STATIC
    src/core/logging/Logger.cpp
    src/core/time/FixedTimestep.cpp

    src/ecs/EntityManager.cpp
    src/ecs/SparseSet.cpp
    src/ecs/Registry.cpp
    src/ecs/CommandBuffer.cpp

    src/simulation/SimulationWorld.cpp
    src/simulation/systems/MovementSystem.cpp
    src/simulation/systems/LifetimeSystem.cpp
    src/simulation/systems/PlayerInputSystem.cpp

    src/input/PhysicalInputState.cpp
    src/input/ActionMap.cpp
    src/input/DefaultBindings.cpp
    src/input/ActionTransitionTracker.cpp
    src/input/InputSystem.cpp
    src/input/InputContextStack.cpp
    src/input/ActionContextResolver.cpp
)

target_include_directories(thj_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_compile_features(thj_core PUBLIC
    cxx_std_23
)

target_link_libraries(thj_core PUBLIC
    spdlog::spdlog
)

thj_enable_warnings(thj_core)

add_library(thj_platform STATIC
    src/platform/input/SdlInputTranslation.cpp
    src/platform/input/SdlGamepadManager.cpp
    src/platform/input/SdlInputAdapter.cpp
)

target_include_directories(thj_platform PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_features(thj_platform PUBLIC
    cxx_std_23
)

target_link_libraries(thj_platform PUBLIC
    thj_core
    SDL3::SDL3
)

thj_enable_warnings(thj_platform)

add_executable(thj_client
    src/client/main.cpp
    src/application/Application.cpp
    src/platform/SdlContext.cpp
)

target_link_libraries(thj_client PRIVATE
    thj_core
    thj_platform
    SDL3::SDL3
)

thj_enable_warnings(thj_client)

if(THJ_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(THJ_BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()