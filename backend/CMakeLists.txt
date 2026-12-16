include(FetchContent)

if(WIN32)
    # Match libosmium's Windows requirements before any Windows headers load.
    add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

# Fetch nlohmann/json
FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.11.2/json.tar.xz
)
FetchContent_MakeAvailable(json)

# Fetch cpp-httplib
FetchContent_Declare(httplib
    URL https://github.com/yhirose/cpp-httplib/archive/refs/tags/v0.14.1.tar.gz
)
FetchContent_MakeAvailable(httplib)

find_package(Threads REQUIRED)
find_package(ZLIB REQUIRED)
find_package(EXPAT REQUIRED)
find_package(BZip2 REQUIRED)
find_package(lz4 CONFIG QUIET)
if(NOT TARGET lz4::lz4)
    find_library(LZ4_LIBRARY NAMES lz4 REQUIRED)
    add_library(lz4::lz4 UNKNOWN IMPORTED)
    set_target_properties(lz4::lz4 PROPERTIES IMPORTED_LOCATION "${LZ4_LIBRARY}")
endif()

add_executable(smart_mobility_backend
    src/main.cpp
    src/model/RoadNetwork.cpp
    src/model/GeneratedCityLoader.cpp
    src/model/MontrealOSMLoader.cpp
    src/routing/Router.cpp
    src/api/HttpServer.cpp
    src/simulation/SimulationEngine.cpp
    src/recommendation/UserProfile.cpp
    src/recommendation/RecommendationEngine.cpp
    src/recommendation/RouteCandidateGenerator.cpp
    src/metrics/MetricsCollector.cpp
)
target_include_directories(smart_mobility_backend PRIVATE include)
target_link_libraries(smart_mobility_backend PRIVATE nlohmann_json::nlohmann_json httplib::httplib Threads::Threads ZLIB::ZLIB EXPAT::EXPAT BZip2::BZip2 lz4::lz4)
if(MSVC)
    target_compile_definitions(smart_mobility_backend PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# The server image needs neither Catch2 nor the benchmark sources.
option(SMART_MOBILITY_SERVER_ONLY "Build only the HTTP backend" OFF)
if(SMART_MOBILITY_SERVER_ONLY)
    return()
endif()

enable_testing()

FetchContent_Declare(
  Catch2
  URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.4.0.tar.gz
)
FetchContent_MakeAvailable(Catch2)

add_executable(run_tests
    tests/test_road_network.cpp
    tests/test_generated_city.cpp
    tests/test_routing.cpp
    tests/test_geographic.cpp
    tests/test_traffic_incidents.cpp
    tests/test_simulation.cpp
    tests/test_recommendation.cpp
    tests/test_metrics_api.cpp
    tests/test_edge_cases.cpp
    src/model/RoadNetwork.cpp
    src/model/GeneratedCityLoader.cpp
    src/model/MontrealOSMLoader.cpp
    src/routing/Router.cpp
    src/api/HttpServer.cpp
    src/simulation/SimulationEngine.cpp
    src/recommendation/UserProfile.cpp
    src/recommendation/RecommendationEngine.cpp
    src/recommendation/RouteCandidateGenerator.cpp
    src/metrics/MetricsCollector.cpp
)
target_include_directories(run_tests PRIVATE include)
target_link_libraries(run_tests PRIVATE Catch2::Catch2WithMain nlohmann_json::nlohmann_json httplib::httplib Threads::Threads ZLIB::ZLIB EXPAT::EXPAT BZip2::BZip2 lz4::lz4)
if(MSVC)
    target_compile_definitions(run_tests PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

include(Catch)
catch_discover_tests(run_tests)

add_executable(run_benchmarks
    benchmarks/benchmark_main.cpp
    src/model/RoadNetwork.cpp
    src/model/GeneratedCityLoader.cpp
    src/model/MontrealOSMLoader.cpp
    src/routing/Router.cpp
    src/api/HttpServer.cpp
    src/simulation/SimulationEngine.cpp
    src/recommendation/UserProfile.cpp
    src/recommendation/RecommendationEngine.cpp
    src/recommendation/RouteCandidateGenerator.cpp
    src/metrics/MetricsCollector.cpp
)
target_include_directories(run_benchmarks PRIVATE include)
target_link_libraries(run_benchmarks PRIVATE nlohmann_json::nlohmann_json httplib::httplib Threads::Threads ZLIB::ZLIB EXPAT::EXPAT BZip2::BZip2 lz4::lz4)
if(MSVC)
    target_compile_definitions(run_benchmarks PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
