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

export const runtime = (us) =>
  us === 0 ? "<1 µs" : us >= 1000 ? `${(us / 1000).toFixed(2)} ms` : `${us} µs`;
