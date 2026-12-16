#pragma once

#include "routing/Router.hpp"
#include <algorithm>
#include <cmath>
#include <optional>

namespace benchmarks {

struct RouteTargets {
    int start;
    int shortEnd;
    int longEnd;
};

// One-way streets and disconnected components can make the first and last
// nodes unreachable from each other. Probe a bounded, deterministic sample
// before timing anything. Both algorithms must solve the same two trips.
inline std::optional<RouteTargets> selectRouteTargets(const model::RoadNetwork& network) {
    using routing::Router;
    constexpr auto objective = routing::RoutingObjective::Fastest;
    const auto& nodes = network.getNodes();
    if (nodes.size() < 6) return std::nullopt;

    const auto probes = std::min<std::size_t>(8, nodes.size());
    for (std::size_t i = 0; i < probes; ++i) {
        const auto offset = i * nodes.size() / probes;
        const int start = nodes[offset].id;
        const int end = nodes[nodes.size() - 1 - offset].id;
        if (start == end) continue;

        const auto path = Router::findRouteAStar(network, start, end, objective);
        if (!path.found || path.nodeIds.size() <= 5) continue;
        const int via = path.nodeIds[4];
        if (via == start || via == end) continue;

        const auto agrees = [&](int target, const routing::RouteResult& astar) {
            if (!astar.found) return false;
            const auto dijkstra = Router::findRouteDijkstra(network, start, target, objective);
            return dijkstra.found && std::abs(dijkstra.estimatedTravelTimeSeconds - astar.estimatedTravelTimeSeconds) < 1e-6;
        };
        if (agrees(end, path) && agrees(via, Router::findRouteAStar(network, start, via, objective))) {
            return RouteTargets{start, via, end};
        }
    }
    return std::nullopt;
}

} // namespace benchmarks
