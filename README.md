# Smart Mobility Simulator

[![Linux and Windows CI](https://github.com/Sraldon24/smart-mobility-simulator/actions/workflows/ci.yml/badge.svg)](https://github.com/Sraldon24/smart-mobility-simulator/actions/workflows/ci.yml)
![C++20](https://img.shields.io/badge/C%2B%2B-20-235584)
![React 19](https://img.shields.io/badge/React-19-20778d)

I built a **C++20 traffic simulator** to study how congestion, road closures and routing algorithms change a trip through downtown Montréal. Pick two points in the React map, compare A* and Dijkstra, then introduce an incident and watch the vehicles reroute.

[Try the live simulator](https://frontend-production-cbf9.up.railway.app/) · [Build and run](#build-and-run) · [Reproduce the benchmarks](docs/performance.md) · [Architecture](docs/architecture.md) · [Deployment](docs/deployment-railway.md)

## How do A* and Dijkstra choose a route?

Imagine you’re trying to get home quickly. Your map has two streets it could check next.

| Street | Time to reach it | Estimated time left | Estimated trip home |
|---|---:|---:|---:|
| Oak | **2 min** | 9 min | 11 min |
| Park | 4 min | 3 min | **7 min** |

**Dijkstra checks Oak first.** It looks at the time from the start to each street. Oak is only 2 minutes away.

**A\* (A-star) checks Park first.** It also estimates how much of the trip is left. Park takes longer to reach, but the whole trip looks quicker at 4 + 3 = 7 minutes.

Checking a street doesn’t mean you’ll drive down it. Both searches can still find the same way home. In the replay, the dots show where the computer looked. The dark line shows where you’d drive.

Try the **practice grid** with the default settings. A\* checks 10 intersections and Dijkstra checks 17. They choose different streets, yet either drive takes 36 seconds. A smaller search can save the computer work without changing your travel time.

### Replay a search

Choose **Compare A* and Dijkstra on a sample** with both points empty, or pick your own start and destination. Press **Replay** or drag the slider. Each colored mark is an intersection that the algorithm explored. Both plots use the same scale and the dark line shows each final route. Switch to **Montréal Downtown** with empty fields to try the trip below.

The [C++ server](backend/src/api/HttpServer.cpp) runs both searches under one lock via `GET /route/compare`, so traffic and closures stay fixed between searches. [The replay](frontend/src/components/AlgorithmComparison.jsx) uses recorded expansion order. The slider advances by nodes explored, independent of processor speed. For repeated timing measurements, use the [benchmark executable](docs/performance.md).

![Route across downtown Montréal. A* explored 6,575 nodes and Dijkstra explored 10,843 on the same 3.22 km trip.](docs/assets/montreal-route.jpg)

On this trip, A* explored **39% fewer nodes** and matched Dijkstra’s travel time estimate. The [shorter trip](docs/performance.md) favored Dijkstra. The map shows the measured route over the [bundled street data](data/montreal/README.md). © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright).

## How it works

- **Routing.** Compare A* and Dijkstra by travel time, distance or traffic. A directed graph represents intersections, road segments and one-way restrictions.
- **Simulation.** Vehicles move along the graph, changing the congestion on the roads they occupy. The engine checks for alternative routes when conditions change.
- **Recommendations.** Compare candidate routes against a driver’s priorities for time, distance, cost and congestion.
- **Visualization.** A React and MapLibre interface requests road data and simulation updates from the C++ HTTP API.

## Architecture

The system is decoupled into pure data models, functional graph algorithms, and a thin HTTP API layer.

```mermaid
flowchart TD
    GCL[GeneratedCityLoader] --> RN
    MOL[MontrealOSMLoader] --> RN

    subgraph Core["C++ backend"]
    RN[(RoadNetwork Graph)]
    Router["A* and Dijkstra"]
    Sim[SimulationEngine]
    Rec[RecommendationEngine]
    end

    RN <--> Router
    Router --> Sim
    Sim --> RN
    Router --> Rec
    RN --> Rec

    Sim --> API[Thin REST API Layer]
    Rec --> API
    RN --> API

    API <--> React[React / MapLibre Frontend]
```

The same road network interface supports the synthetic 5 × 5 grid used in unit tests and the OpenStreetMap extract used for the Montréal demo. The C++ backend uses libosmium, cpp-httplib and nlohmann/json.

## Build and run

You need a C++20 compiler, CMake 3.20 or newer, Ninja and Node.js 22. On Ubuntu, install the native dependencies with the packages used in [CI](.github/workflows/ci.yml).

```sh
sudo apt-get update
sudo apt-get install -y g++ cmake ninja-build libbz2-dev libexpat1-dev zlib1g-dev liblz4-dev libosmium2-dev
```

### 1. Start the backend

```sh
git clone https://github.com/Sraldon24/smart-mobility-simulator.git
cd smart-mobility-simulator
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --parallel
./build/backend/smart_mobility_backend --city montreal
```

Omit `--city montreal` to start with the generated grid. For Windows builds, see the [vcpkg setup](.github/workflows/ci.yml).

### 2. Launch the frontend

Open a second terminal in the repository root.

```sh
cd frontend
npm ci
npm run dev
```

Open the local URL printed by Vite, usually [localhost:5173](http://localhost:5173). Select **Try a sample journey** or choose two points on the map. The Route, Traffic and Insights tabs expose the route comparison and incident controls.

## Tests and benchmarks

Run these commands from the repository root after the build. The deployment tests start a backend, so stop any running local instance first.

```sh
ctest --test-dir build/backend -C Release --output-on-failure
python3 tests/test_deployment.py build/backend/smart_mobility_backend
(cd frontend && node --test)
./build/backend/run_benchmarks data/montreal/downtown.osm.pbf
```

[Catch2 tests](backend/tests) cover routing, simulation, traffic incidents, metrics, recommendations and benchmark selection. The [benchmark notes](docs/performance.md) explain the workload, timing method and example results.

## Map data

The repository and backend image include a 449 KiB downtown extract. To run the server with a larger map, set `OSM_PBF_PATH` to the absolute path of a local Montréal PBF. See the [dataset notes](data/montreal/README.md) for coverage, attribution and reproduction.

## Engineering notes

- [Architecture and component boundaries](docs/architecture.md)
- [Routing and simulation performance](docs/performance.md)
- [Backend audit and baseline](docs/backend-audit.md)
- [Railway deployment](docs/deployment-railway.md)

## 🛣 Roadmap

**Completed (MVP 1-7):**

- [x] Shared RoadNetwork and C++ Backend
- [x] Generated City & Montreal OSM Importer
- [x] Dijkstra and A* Routing Algorithms
- [x] Deterministic Simulation & Emergent Congestion
- [x] Multi-Objective Route Recommendations
- [x] React Frontend Visualization
- [x] Automated Tests, Benchmarks, and Cross-Platform CI

**Future Ideas:**

- Spatial partitioning for multithreaded simulation updates
- Contraction Hierarchies (CH) for sub-millisecond continent-scale routing
- Support for complex intersections and traffic lights
- Custom memory arena allocators for A* priority queues

---

## 🤖 AI Assistance Statement

I used AI tools for boilerplate, test data and UI scaffolding while learning modern C++. The architectural design, memory optimizations, testing strategy and cross-platform build are my own work. I also used AI assistance to correct the benchmark selection logic, run the updated measurements and document the results. The paired search endpoint, replay interface and their tests were developed with AI assistance.
