#include <iostream>
#include <chrono>
#include <vector>
#include <functional>
#include <algorithm>
#include <numeric>
#include <iomanip>

#include "model/GeneratedCityLoader.hpp"
#include "model/MontrealOSMLoader.hpp"
#include "routing/Router.hpp"
#include "simulation/SimulationEngine.hpp"
#include "recommendation/RouteCandidateGenerator.hpp"
#include "recommendation/RecommendationEngine.hpp"

#include "RouteTargets.hpp"
#include "utils/Logger.hpp"

struct BenchmarkResult {
    double averageMs{0};
    double medianMs{0};
    double minMs{0};
    double maxMs{0};
};

BenchmarkResult runBenchmark(int warmupRuns, int measuredRuns, const std::function<void()>& fn) {
    for (int i = 0; i < warmupRuns; ++i) {
        fn();
    }
    
    std::vector<double> times;
    times.reserve(measuredRuns);
    
    for (int i = 0; i < measuredRuns; ++i) {
        auto start = std::chrono::steady_clock::now();
        fn();
        auto end = std::chrono::steady_clock::now();
        times.push_back(std::chrono::duration<double, std::milli>(end - start).count());
    }
    
    std::sort(times.begin(), times.end());
    double sum = std::accumulate(times.begin(), times.end(), 0.0);
    
    BenchmarkResult res;
    res.minMs = times.front();
    res.maxMs = times.back();
    res.averageMs = sum / times.size();
    res.medianMs = times[times.size() / 2];
    if (times.size() % 2 == 0) {
        res.medianMs = (times[times.size() / 2 - 1] + times[times.size() / 2]) / 2.0;
    }
    
    return res;
}

void printResult(const std::string& name, const BenchmarkResult& res) {
    std::cout << std::left << std::setw(35) << name 
              << " Avg: " << std::setw(8) << res.averageMs << " ms  "
              << " Med: " << std::setw(8) << res.medianMs << " ms  "
              << " Min: " << std::setw(8) << res.minMs << " ms  "
              << " Max: " << std::setw(8) << res.maxMs << " ms\n";
}

int main(int argc, char** argv) {
    utils::Logger::setLevel(utils::LogLevel::Warn);
    std::string pbfFile = "data/montreal/downtown.osm.pbf";
    if (argc > 1) {
        pbfFile = argv[1];
    }
    
    std::cout << "=========================================\n";
    std::cout << "       SMART MOBILITY BENCHMARKS         \n";
    std::cout << "=========================================\n\n";

    // 1. GENERATED CITY
    std::cout << "--- GENERATED CITY ---\n";
    model::RoadNetwork genNetwork = model::GeneratedCityLoader::generate5x5Grid();
    
    printResult("GenCity Dijkstra Fastest", runBenchmark(10, 1000, [&]() {
        auto r = routing::Router::findRouteDijkstra(genNetwork, 0, 24, routing::RoutingObjective::Fastest);
    }));
    
    printResult("GenCity A* Fastest", runBenchmark(10, 1000, [&]() {
        auto r = routing::Router::findRouteAStar(genNetwork, 0, 24, routing::RoutingObjective::Fastest);
    }));
    
    printResult("GenCity Dijkstra Shortest", runBenchmark(10, 1000, [&]() {
        auto r = routing::Router::findRouteDijkstra(genNetwork, 0, 24, routing::RoutingObjective::Shortest);
    }));

    // 2. MONTREAL (OSM IMPORT)
    std::cout << "\n--- MONTREAL (" << pbfFile << ") ---\n";
    model::RoadNetwork mtlNetwork;
    printResult("OSM load (cache if present)", runBenchmark(0, 1, [&]() {
        smart_mobility::model::MontrealOSMLoader loader;
        mtlNetwork = loader.load(pbfFile);
    }));
    
    if (mtlNetwork.getNodes().empty()) {
        std::cerr << "Failed to load Montreal network for benchmarks.\n";
        return 1;
    }

    if (const auto targets = benchmarks::selectRouteTargets(mtlNetwork)) {
        const auto [start, shortEnd, longEnd] = *targets;
        std::cout << "Montreal routes: start=" << start << " short=" << shortEnd
                  << " long=" << longEnd << "\n";

        const auto measure = [&](const std::string& label, int end,
                                 routing::RoutingAlgorithm algorithm, int warmups, int runs) {
            const auto sample = routing::Router::findRoute(
                mtlNetwork, start, end, algorithm, routing::RoutingObjective::Fastest);
            std::cout << "  " << sample.nodeIds.size() - 1 << " edges, "
                      << sample.totalCost << " m, " << sample.estimatedTravelTimeSeconds
                      << " s, " << sample.nodesExplored << " nodes explored\n";
            printResult(label, runBenchmark(warmups, runs, [&]() {
                routing::Router::findRoute(mtlNetwork, start, end, algorithm,
                                           routing::RoutingObjective::Fastest);
            }));
        };
        using routing::RoutingAlgorithm;
        measure("Mtl Dijkstra Short", shortEnd, RoutingAlgorithm::Dijkstra, 10, 100);
        measure("Mtl A* Short", shortEnd, RoutingAlgorithm::AStar, 10, 100);
        measure("Mtl Dijkstra Long", longEnd, RoutingAlgorithm::Dijkstra, 5, 50);
        measure("Mtl A* Long", longEnd, RoutingAlgorithm::AStar, 5, 50);
    } else {
        std::cout << "No suitable route pair. Skipping Montreal routing benchmarks.\n";
    }

    // 3. SIMULATION
    std::cout << "\n--- SIMULATION (Generated City) ---\n";
    auto simTest = [&](int vehicles) {
        auto simulationGrid = model::GeneratedCityLoader::generate5x5Grid();
        simulation::SimulationEngine engine(simulationGrid);
        engine.spawnVehiclesBatch(vehicles);
        printResult("Sim Update " + std::to_string(vehicles) + " veh", runBenchmark(5, 100, [&]() {
            engine.update(1.0);
        }));
    };
    simTest(10);
    simTest(50);
    simTest(100);
    simTest(500);

    // 4. RECOMMENDATIONS
    std::cout << "\n--- RECOMMENDATIONS ---\n";
    std::vector<recommendation::RouteCandidate> candidates;
    printResult("Candidate Gen (0->24)", runBenchmark(10, 1000, [&]() {
        candidates = recommendation::RouteCandidateGenerator::generateCandidates(genNetwork, 0, 24);
    }));
    
    recommendation::UserProfile profile = recommendation::makeProfile(recommendation::UserPreference::Balanced);
    printResult("Candidate Scoring", runBenchmark(10, 10000, [&]() {
        auto rec = recommendation::RecommendationEngine::recommend(candidates, profile);
    }));

    std::cout << "\n=========================================\n";
    return 0;
}
