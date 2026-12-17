// Align both searches on one local plane. The practice grid already has a
// downward y axis, while Montréal uses east-positive longitude and latitude.
export function projectSearches(city, pair, width, height) {
  const geographic = pair.mode === "montreal";
  const visited = new Set([
    ...pair.astar.expansionOrder,
    ...pair.dijkstra.expansionOrder,
  ]);
  const points = new Map();
  let west = Infinity,
    east = -Infinity,
    top = Infinity,
    bottom = -Infinity;
  for (const node of city.nodes) {
    const x = node.x;
    const y = geographic ? -node.y : node.y;
    points.set(node.id, { x, y });
    if (geographic && !visited.has(node.id)) continue;
    west = Math.min(west, x);
    east = Math.max(east, x);
    top = Math.min(top, y);
    bottom = Math.max(bottom, y);
  }
  const aspect = geographic
    ? Math.cos((((top + bottom) / 2) * Math.PI) / 180)
    : 1;
  const scale =
    Math.min(
      width / Math.max((east - west) * aspect, 1e-8),
      height / Math.max(bottom - top, 1e-8),
    ) * 0.87;
  for (const point of points.values()) {
    point.x = width / 2 + (point.x - (west + east) / 2) * aspect * scale;
    point.y = height / 2 + (point.y - (top + bottom) / 2) * scale;
  }
  return points;
}

export function searchSummary(pair) {
  const a = pair.astar.nodesExplored;
  const d = pair.dijkstra.nodesExplored;
  if (a === d)
    return "Both searches explored the same number of intersections.";
  const difference = (100 * Math.abs(d - a)) / Math.max(a, d);
  const percent = difference < 1 ? "under 1%" : Math.round(difference) + "%";
  return `${a < d ? "A*" : "Dijkstra"} explored ${percent} fewer intersections on this trip.`;
}

// Count route choices separately from search effort. Two equally fast paths
// can use different streets, and rounding the displayed travel time can hide a gap.
export function routeOutcome({ astar, dijkstra }) {
  const sameStreets =
    astar.nodeIds.length === dijkstra.nodeIds.length &&
    astar.nodeIds.every((id, i) => id === dijkstra.nodeIds[i]);
  const sameTime =
    Math.abs(
      astar.estimatedTravelTimeSeconds - dijkstra.estimatedTravelTimeSeconds,
    ) < 1e-6;
  const sameLength =
    Math.abs(astar.totalDistanceMeters - dijkstra.totalDistanceMeters) < 1e-6;
  if (sameStreets && sameTime && sameLength)
    return "Both found the same route.";
  if (sameTime)
    return sameStreets
      ? "Both trips take the same time."
      : "They chose different streets with the same drive time.";
  if (sameLength) return "Both routes cover the same distance.";
  return "They found different routes.";
}

export const runtime = (us) =>
  us === 0 ? "<1 µs" : us >= 1000 ? `${(us / 1000).toFixed(2)} ms` : `${us} µs`;
