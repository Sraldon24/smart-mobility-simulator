#include "routing/Router.hpp"
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <limits>
#include <algorithm>
#include <cmath>
#include <chrono>
#include "utils/Timer.hpp"
#include "utils/Logger.hpp"

namespace routing {

RouteResult Router::findRouteDijkstra(const model::RoadNetwork& network, int startNodeId, int destNodeId, RoutingObjective objective, std::vector<int>* expansionOrder) {
    auto startTime = std::chrono::steady_clock::now();
    std::size_t nodesExplored = 0;
    if (expansionOrder) expansionOrder->clear();

    if (!network.getNodeById(startNodeId) || !network.getNodeById(destNodeId)) {
        auto endTime = std::chrono::steady_clock::now();
        auto runtime = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime).count();
        return RouteResult{false, {}, 0.0, 0.0, 0, runtime};
    }

    if (startNodeId == destNodeId) {
        auto endTime = std::chrono::steady_clock::now();
        auto runtime = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime).count();
        return RouteResult{true, {startNodeId}, 0.0, 0.0, 0, runtime};
    }

    size_t nodeCount = network.getNodes().size();
    int maxId = 0;
    if (nodeCount > 0) maxId = network.getNodes().back().id;
    size_t vecSize = std::max(nodeCount, static_cast<size_t>(maxId + 1));

/*
 * Dijkstra's Algorithm Overview:
 * Complexity: O((V + E) log V) where V = nodes, E = edges.
 * 
 * 1. Start node distance is 0. All others are effectively infinity.
 * 2. Repeatedly pull the "cheapest known node" from a Priority Queue.
 * 3. "Relax" outgoing edges: check if going through this node offers
 *    a cheaper path to the neighbor than the neighbor's current best path.
 * 4. Record predecessor for path reconstruction.
 */
    std::vector<double> dist(vecSize, std::numeric_limits<double>::infinity());
    std::vector<const model::Road*> prevRoad(vecSize, nullptr);
    
    // priority_queue acts as the min-heap. It always keeps the node with the
    // lowest cost at the top. This guarantees we explore shortest paths first.
    using PQueueItem = std::pair<double, int>;
    std::priority_queue<PQueueItem, std::vector<PQueueItem>, std::greater<PQueueItem>> pq;

    dist[startNodeId] = 0.0;
    pq.push({0.0, startNodeId});

    bool found = false;

    while (!pq.empty()) {
        auto [currentCost, u] = pq.top();
        pq.pop();

        // Stale entry check: We cannot arbitrarily remove entries from a 
        // std::priority_queue when a cheaper path is found. Instead, we just
        // add the new cheaper entry. When we later pop the older, more expensive
        // entry, we ignore it here.
        if (currentCost > dist[u]) continue;

        nodesExplored++;
        if (expansionOrder) expansionOrder->push_back(u);

        if (u == destNodeId) {
            found = true;
            break;
        }

        // Direct adjacency lookup is O(out-degree). 
        // Much faster than checking all edges in the graph.
        for (const model::Road* road : network.getOutgoingRoads(u)) {
            if (road->closed) continue;
            
            int v = road->to;
            double weight = road->distanceMeters;
            if (objective == RoutingObjective::Fastest) {
                weight = road->getTravelTimeSeconds();
            } else if (objective == RoutingObjective::LeastTraffic) {
                weight = road->distanceMeters * road->getEffectiveTrafficFactor();
            }

            // Relaxation:
            // "Is the cost to get to 'v' via 'u' cheaper than the best 
            // cost we already know for 'v'?"
            if (dist[u] + weight < dist[v]) {
                dist[v] = dist[u] + weight;
                prevRoad[v] = road;
                pq.push({dist[v], v});
            }
        }
    }

    if (!found) {
        auto endTime = std::chrono::steady_clock::now();
        auto runtime = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime).count();
        return RouteResult{false, {}, 0.0, 0.0, nodesExplored, runtime};
    }

    std::vector<int> path;
    double totalDist = 0.0;
    double totalTime = 0.0;
    int curr = destNodeId;
    
    // Path reconstruction:
    // We only stored `prevRoad` pointing backwards from the destination
    // back to the start. We follow these pointers backward, pushing them
    // to `path`, then `std::reverse` the vector to get the forward sequence.
    while (curr != startNodeId) {
        path.push_back(curr);
        const model::Road* road = prevRoad[curr];
        totalDist += road->distanceMeters;
        totalTime += road->getTravelTimeSeconds();
        curr = road->from;
    }
    path.push_back(startNodeId);
    std::reverse(path.begin(), path.end());

    auto endTime = std::chrono::steady_clock::now();
    auto runtime = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime).count();
    
    return RouteResult{true, path, totalDist, totalTime, nodesExplored, runtime};
}

/*
 * A* Algorithm Overview:
 * A* extends Dijkstra by prioritizing nodes using an estimate of the remaining 
 * cost to the destination.
 * 
 * gScore(n) = actual cost from start to n
 * h(n) = estimated (heuristic) cost from n to destination
 * fScore(n) = gScore(n) + h(n)
 * 
 * The priority queue orders by fScore.
 * IMPORTANT: The heuristic must be 'admissible' (it must never overestimate 
 * the real cost). If it overestimates, A* might return a suboptimal route.
 */
RouteResult Router::findRouteAStar(const model::RoadNetwork& network, int startNodeId, int destNodeId, RoutingObjective objective, std::vector<int>* expansionOrder) {
    auto startTime = std::chrono::steady_clock::now();
    std::size_t nodesExplored = 0;
    if (expansionOrder) expansionOrder->clear();

    const model::Node* startNode = network.getNodeById(startNodeId);
    const model::Node* destNode = network.getNodeById(destNodeId);

    if (!startNode || !destNode) {
        auto endTime = std::chrono::steady_clock::now();
        auto runtime = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime).count();
        return RouteResult{false, {}, 0.0, 0.0, 0, runtime};
    }

    if (startNodeId == destNodeId) {
        auto endTime = std::chrono::steady_clock::now();
        auto runtime = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime).count();
        return RouteResult{true, {startNodeId}, 0.0, 0.0, 0, runtime};
    }

    size_t nodeCount = network.getNodes().size();
    int maxId = 0;
    if (nodeCount > 0) maxId = network.getNodes().back().id;
    size_t vecSize = std::max(nodeCount, static_cast<size_t>(maxId + 1));

    const auto& nodes = network.getNodes();

    // Heuristic function (h) calculation
    auto heuristic = [&](int u) {
        const model::Node* n = nullptr;
        if (u >= 0 && static_cast<size_t>(u) < nodes.size() && nodes[u].id == u) {
            n = &nodes[u];
        } else {
            n = network.getNodeById(u);
        }
        if (!n) return 0.0;
        
        double dist = 0.0;
        if (network.getCoordinateSystem() == model::CoordinateSystem::Geographic) {
            // Haversine estimates great-circle distance on Earth.
            // Raw coordinate subtraction cannot be treated as distance because 
            // degrees of longitude physically shrink near the poles.
            constexpr double R = 6371000.0;
            constexpr double PI = 3.14159265358979323846;
            double lat1 = n->y, lon1 = n->x, lat2 = destNode->y, lon2 = destNode->x;
            double dLat = (lat2 - lat1) * PI / 180.0;
            double dLon = (lon2 - lon1) * PI / 180.0;
            lat1 = lat1 * PI / 180.0;
            lat2 = lat2 * PI / 180.0;
            double a = std::sin(dLat / 2) * std::sin(dLat / 2) +
                       std::sin(dLon / 2) * std::sin(dLon / 2) * std::cos(lat1) * std::cos(lat2);
            double c = 2 * std::atan2(std::sqrt(a), std::sqrt(1 - a));
            dist = R * c;
        } else {
            double dx = n->x - destNode->x;
            double dy = n->y - destNode->y;
            dist = std::sqrt(dx*dx + dy*dy);
        }

        if (objective == RoutingObjective::Fastest) {
            if (network.getCoordinateSystem() == model::CoordinateSystem::Geographic) {
                return dist / (120.0 / 3.6);
            } else {
                return dist / (50.0 / 3.6);
            }
        } else if (objective == RoutingObjective::LeastTraffic) {
            return dist;
        }
        return dist;
    };

    std::vector<double> gScore(vecSize, std::numeric_limits<double>::infinity());
    std::vector<const model::Road*> prevRoad(vecSize, nullptr);
    std::vector<bool> closedSet(vecSize, false);
    
    using PQueueItem = std::pair<double, int>;
    std::priority_queue<PQueueItem, std::vector<PQueueItem>, std::greater<PQueueItem>> pq;

    gScore[startNodeId] = 0.0;
    pq.push({heuristic(startNodeId), startNodeId});

    bool found = false;

    while (!pq.empty()) {
        auto [currentFScore, u] = pq.top();
        pq.pop();

        if (closedSet[u]) continue;
        closedSet[u] = true;
        
        nodesExplored++;
        if (expansionOrder) expansionOrder->push_back(u);

        if (u == destNodeId) {
            found = true;
            break;
        }

        for (const model::Road* road : network.getOutgoingRoads(u)) {
            if (road->closed) continue;
            
            int v = road->to;
            double weight = road->distanceMeters;
            if (objective == RoutingObjective::Fastest) {
                weight = road->getTravelTimeSeconds();
            } else if (objective == RoutingObjective::LeastTraffic) {
                weight = road->distanceMeters * road->getEffectiveTrafficFactor();
            }
            
            double tentative_gScore = gScore[u] + weight;
            if (tentative_gScore < gScore[v]) {
                prevRoad[v] = road;
                gScore[v] = tentative_gScore;
                double fScore = tentative_gScore + heuristic(v);
                pq.push({fScore, v});
            }
        }
    }

    if (!found) {
        auto endTime = std::chrono::steady_clock::now();
        auto runtime = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime).count();
        return RouteResult{false, {}, 0.0, 0.0, nodesExplored, runtime};
    }

    std::vector<int> path;
    double totalDist = 0.0;
    double totalTime = 0.0;
    int curr = destNodeId;
    
    while (curr != startNodeId) {
        path.push_back(curr);
        const model::Road* road = prevRoad[curr];
        totalDist += road->distanceMeters;
        totalTime += road->getTravelTimeSeconds();
        curr = road->from;
    }
    path.push_back(startNodeId);
    std::reverse(path.begin(), path.end());

    auto endTime = std::chrono::steady_clock::now();
    auto runtime = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime).count();

    return RouteResult{true, path, totalDist, totalTime, nodesExplored, runtime};
}

RouteResult Router::findRoute(const model::RoadNetwork& network, int startNodeId, int destNodeId, RoutingAlgorithm algorithm, RoutingObjective objective) {
    if (algorithm == RoutingAlgorithm::Dijkstra) {
        return findRouteDijkstra(network, startNodeId, destNodeId, objective);
    } else if (algorithm == RoutingAlgorithm::AStar) {
        return findRouteAStar(network, startNodeId, destNodeId, objective);
    }
    return RouteResult{false, {}, 0.0, 0.0, 0, 0};
}

} // namespace routing
