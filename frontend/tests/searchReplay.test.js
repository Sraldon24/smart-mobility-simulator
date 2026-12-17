import assert from "node:assert/strict";
import test from "node:test";
import {
  projectSearches,
  routeOutcome,
  runtime,
  searchSummary,
} from "../src/features/simulator/searchReplay.js";

test("the explanation distinguishes identical routes from equally fast alternatives", () => {
  const astar = {
    nodeIds: [0, 5, 6],
    estimatedTravelTimeSeconds: 14.4,
    totalDistanceMeters: 200,
  };
  const dijkstra = { ...astar, nodeIds: [0, 1, 6] };
  assert.match(routeOutcome({ astar, dijkstra: { ...astar } }), /same route/);
  assert.match(
    routeOutcome({ astar, dijkstra }),
    /different streets with the same drive time/,
  );
  const longer = { ...dijkstra, nodeIds: [...astar.nodeIds, 7] };
  assert.doesNotMatch(routeOutcome({ astar, dijkstra: longer }), /same route/);
});

test("rounded display values never imply an exact tie", () => {
  const astar = {
    nodeIds: [0, 1],
    estimatedTravelTimeSeconds: 36,
    totalDistanceMeters: 500,
  };
  const dijkstra = {
    ...astar,
    nodeIds: [0, 2, 1],
    estimatedTravelTimeSeconds: 36.01,
  };
  assert.match(routeOutcome({ astar, dijkstra }), /same distance/);
  assert.match(
    routeOutcome({
      astar,
      dijkstra: { ...dijkstra, totalDistanceMeters: 501 },
    }),
    /different routes/,
  );
});

test("a tie and sub-microsecond times never imply a speed advantage", () => {
  const pair = {
    astar: { nodesExplored: 12 },
    dijkstra: { nodesExplored: 12 },
  };
  assert.match(searchSummary(pair), /same number/);
  assert.equal(runtime(0), "<1 µs");
  assert.equal(runtime(270), "270 µs");
  assert.equal(runtime(1234), "1.23 ms");
});

test("relative savings use the larger search as the baseline", () => {
  const astar = { nodesExplored: 6575 },
    dijkstra = { nodesExplored: 10843 };
  assert.match(searchSummary({ astar, dijkstra }), /^A\* explored 39% fewer/);
  assert.match(
    searchSummary({ astar: dijkstra, dijkstra: astar }),
    /^Dijkstra explored 39% fewer/,
  );
});

test("the same extent fits both searches and keeps north up on the city map", () => {
  const city = {
    nodes: [
      { id: 1, x: -73.57, y: 45.51 },
      { id: 5, x: -73.57, y: 45.5 },
      { id: 3, x: -73.59, y: 45.5 },
      { id: 4, x: -73, y: 47 },
    ],
  };
  const pair = {
    mode: "montreal",
    astar: { expansionOrder: [1, 5] },
    dijkstra: { expansionOrder: [1, 3, 5] },
  };
  const projected = projectSearches(city, pair, 100, 60);
  for (const id of [1, 3, 5]) {
    const p = projected.get(id);
    assert.ok(p.x >= 0 && p.x <= 100 && p.y >= 0 && p.y <= 60);
  }
  assert.ok(projected.get(1).y < projected.get(5).y);
  assert.ok(projected.get(3).x < projected.get(5).x);
  assert.ok(projected.get(4).x > 100);
  const grid = projectSearches(city, { ...pair, mode: "generated" }, 100, 60);
  assert.ok(grid.get(1).y > grid.get(5).y);
});
