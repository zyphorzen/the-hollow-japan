find_package(Catch2 3 CONFIG REQUIRED)

add_executable(thj_tests
    unit/core/logging/LoggerTests.cpp
    unit/core/TypesTests.cpp
    unit/core/math/FixedPointTests.cpp
    unit/core/world/CoordinatesTests.cpp
    unit/core/time/SimulationTimeTests.cpp
    unit/core/time/FixedTimestepTests.cpp

    unit/ecs/EntityManagerTests.cpp
    unit/ecs/SparseSetTests.cpp
    unit/ecs/ComponentStorageTests.cpp
    unit/ecs/RegistryTests.cpp
    unit/ecs/QueryTests.cpp
    unit/ecs/CommandBufferTests.cpp
    unit/ecs/EntityGenerationTests.cpp
    unit/ecs/EcsInvariantTests.cpp

    unit/simulation/MovementSystemTests.cpp
    unit/simulation/LifetimeSystemTests.cpp
    unit/simulation/SimulationWorldTests.cpp
    unit/simulation/DeterministicReplayTests.cpp
    unit/simulation/PlayerInputSystemTests.cpp
    unit/simulation/PlayerInputIntegrationTests.cpp
    unit/simulation/PlayerInputAuditTests.cpp

    unit/input/InputTypesTests.cpp
    unit/input/InputActionTests.cpp
    unit/input/InputMathTests.cpp
    unit/input/PhysicalInputStateTests.cpp
    unit/input/ActionBindingTests.cpp
    unit/input/ActionMapTests.cpp
    unit/input/DefaultBindingsTests.cpp
    unit/input/ActionTransitionTrackerTests.cpp
    unit/input/InputSystemTests.cpp
    unit/input/InputTickIntegrationTests.cpp
    unit/input/InputContextStackTests.cpp
    unit/input/ActionContextResolverTests.cpp
    unit/input/InputContextIntegrationTests.cpp
    unit/input/GlobalActionTests.cpp
    unit/input/InputInvariantAuditTests.cpp
    unit/input/InputContextAuditTests.cpp
)

target_include_directories(thj_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(thj_tests PRIVATE
    thj_core
    Catch2::Catch2WithMain
)

thj_enable_warnings(thj_tests)

add_executable(thj_platform_tests
    unit/platform/input/SdlInputTranslationTests.cpp
    unit/platform/input/SdlGamepadManagerTests.cpp
    unit/platform/input/SdlInputAdapterTests.cpp
    unit/platform/input/SdlInputLifecycleAuditTests.cpp
)

target_include_directories(thj_platform_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(thj_platform_tests PRIVATE
    thj_platform
    Catch2::Catch2WithMain
)

thj_enable_warnings(thj_platform_tests)

include(Catch)

catch_discover_tests(
    thj_tests
    DISCOVERY_MODE PRE_TEST
    PROPERTIES LABELS core
)

catch_discover_tests(
    thj_platform_tests
    DISCOVERY_MODE PRE_TEST
    PROPERTIES LABELS platform
)