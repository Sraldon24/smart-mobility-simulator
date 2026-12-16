# Routing benchmark

The [benchmark executable](../backend/benchmarks/benchmark_main.cpp) times Dijkstra and A* against the same pairs of intersections. Both algorithms minimize estimated travel time. The clock measures the work required to find a route, independently of the trip duration.

## Reproduce the run

Start in the repository root. Install the [build prerequisites](../README.md#build-and-run) first.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --target run_benchmarks
./build/backend/run_benchmarks data/montreal/downtown.osm.pbf
```

The path argument is optional when starting from the repository root. With a multi-configuration Windows build, use the Release configuration and run `build/backend/Release/run_benchmarks.exe`. The [downtown extract](../data/montreal/README.md) contains 23,004 nodes and 37,521 directed road segments after import. The loader can reuse a local binary cache, so its one-time load measurement is reported separately.

## Example run on the bundled map

Linux x86-64, AMD EPYC 9V74, GCC 14.2, C++20 with `-O3 -DNDEBUG`. The table shows the median of a single run for each algorithm. The graph stayed fixed, with no simulated vehicles or incidents.

| From → to | Edges | Dijkstra median | A* median | Nodes explored, Dijkstra / A* |
| --- | ---: | ---: | ---: | ---: |
| 2875 → 9877 | 4 | 5.31 µs | 6.53 µs | 23 / 21 |
| 2875 → 20128 | 236 | 1.144 ms | 1.049 ms | 10,843 / 6,575 |

On the 3.22 km trip, A* explored 39% fewer nodes. Both algorithms returned an estimated travel time of 237.82 seconds. On the four-edge trip, Dijkstra was faster despite visiting two extra nodes. The geographic heuristic has a cost, especially on a short search. These measurements cover two specific trips and can vary with machine load and compiler.

## How the measurements work

1. [Select trips](../backend/benchmarks/RouteTargets.hpp) by probing at most eight deterministic pairs. The first and last nodes in this extract have no directed path between them. The next pair provides a reachable trip of more than four edges. Its fourth hop supplies the short destination.
2. Before timing, require both algorithms to find both trips and agree on travel time within one microsecond. If none of the sampled pairs qualifies, skip the four Montréal route measurements. The simulation and recommendation scenarios still run.
3. Warm up each short search 10 times, then time 100 calls. For the longer search, use 5 warmups and 50 calls. Each timed call includes allocating the search state and reconstructing the route. Sample the number of explored nodes outside the timed loop.
4. Use a monotonic clock and fractional milliseconds to preserve sub-microsecond samples. Sort samples and report the mean, median, minimum and maximum.

## Implementation notes

- The loader maps sparse OpenStreetMap identifiers to dense internal IDs. The router indexes distance and predecessor vectors by those IDs and traverses an adjacency list.
- The simulation uses a separate generated 5 × 5 grid for each vehicle count. It tracks occupied roads to avoid resetting every road on every update. Each measurement advances the simulation, so vehicles may arrive during the run.
- The regression cases in [test_edge_cases.cpp](../backend/tests/test_edge_cases.cpp) cover an empty network, disconnected nodes, a route that is too short and a reachable fallback pair.

Map data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), available under the Open Database License.
