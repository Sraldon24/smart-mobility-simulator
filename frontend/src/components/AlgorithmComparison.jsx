import { useEffect, useMemo, useRef, useState } from "react";
import { ArrowLeft, Pause, Play, RotateCcw } from "lucide-react";
import {
  projectSearches,
  routeOutcome,
  runtime,
  searchSummary,
} from "../features/simulator/searchReplay";
import AlgorithmGuide from "./routing/AlgorithmGuide";
import "./searchReplay.css";

const WIDTH = 800;
const HEIGHT = 500;
const objectives = {
  fastest: {
    label: "Fastest",
    astar:
      "Adds the time so far to a guess for the time left. It checks the lowest total first.",
    dijkstra:
      "Checks the places you can reach soonest from the start, in any direction.",
  },
  shortest: {
    label: "Shortest",
    astar:
      "Adds the distance so far to the straight-line distance left. It checks the lowest total first.",
    dijkstra:
      "Checks the places closest to the start by road, in any direction.",
  },
  least_traffic: {
    label: "Least traffic",
    astar:
      "Counts busy roads as longer, then adds the straight-line distance left to reach the finish.",
    dijkstra:
      "Counts busy roads as longer and checks the shortest paths from the start first.",
  },
};

// Cache the static road network once per snapshot, shared by both panels.
// Scrubbing a replay never requests another route or advances the simulation.
function drawRoads(city, points, grid) {
  const layer = document.createElement("canvas");
  layer.width = WIDTH;
  layer.height = HEIGHT;
  const ctx = layer.getContext("2d");
  ctx.strokeStyle = grid ? "#c7d5ce" : "#d7e1db";
  ctx.lineWidth = grid ? 7 : 1.6;
  ctx.beginPath();
  for (const road of city.roads) {
    if (road.closed) continue;
    const a = points.get(road.from);
    const b = points.get(road.to);
    if (!a || !b) continue;
    ctx.moveTo(a.x, a.y);
    ctx.lineTo(b.x, b.y);
  }
  ctx.stroke();
  return layer;
}

function SearchPlot({ name, result, color, step, drawing, explanation }) {
  const chart = useRef(null);
  const count = Math.min(step, result.nodesExplored);
  useEffect(() => {
    const ctx = chart.current.getContext("2d");
    const { points, grid, layer } = drawing;
    ctx.clearRect(0, 0, WIDTH, HEIGHT);
    ctx.drawImage(layer, 0, 0);
    function dot(id, radius, fill, border) {
      const p = points.get(id);
      if (!p) return;
      ctx.beginPath();
      ctx.arc(p.x, p.y, radius, 0, Math.PI * 2);
      ctx.fillStyle = fill;
      ctx.fill();
      if (border) {
        ctx.strokeStyle = border;
        ctx.lineWidth = 3;
        ctx.stroke();
      }
    }
    if (grid) for (const id of points.keys()) dot(id, 13, "#fff", "#b1c4b9");
    ctx.globalAlpha = grid ? 1 : 0.78;
    ctx.fillStyle = color;
    for (let i = 0; i < count; i++) {
      const id = result.expansionOrder[i];
      const p = points.get(id);
      if (grid) dot(id, 15, color);
      else if (p) ctx.fillRect(p.x - 2, p.y - 2, 4, 4);
    }
    ctx.globalAlpha = 1;
    if (count === result.nodesExplored) {
      ctx.lineJoin = "round";
      ctx.beginPath();
      for (const id of result.nodeIds) {
        const p = points.get(id);
        if (p) ctx.lineTo(p.x, p.y);
      }
      ctx.lineWidth = grid ? 16 : 10;
      ctx.strokeStyle = "#fff";
      ctx.stroke();
      ctx.lineWidth = grid ? 9 : 5;
      ctx.strokeStyle = "#173c36";
      ctx.stroke();
    } else if (count > 0) {
      dot(result.expansionOrder[count - 1], grid ? 20 : 9, color, "#fff");
    }
    dot(result.start, grid ? 18 : 12, "#087f68", "#fff");
    dot(result.end, grid ? 18 : 12, "#dc713d", "#fff");
  }, [drawing, result, count, color]);

  return (
    <section
      className="search-plot"
      style={{ "--trace": color }}
      aria-label={name}
    >
      <header>
        <h3>{name}</h3>
        <span>Search {runtime(result.runtimeMicroseconds)}</span>
      </header>
      <p className="search-rule">{explanation}</p>
      <canvas
        ref={chart}
        width={WIDTH}
        height={HEIGHT}
        aria-label={`${name} search from ${result.start} to ${result.end}`}
      />
      <strong>
        {count.toLocaleString()}{" "}
        <small>of {result.nodesExplored.toLocaleString()} explored</small>
      </strong>
      <p>
        {(result.totalDistanceMeters / 1000).toFixed(2)} km ·{" "}
        {result.estimatedTravelTimeSeconds.toFixed(1)} s travel time
      </p>
    </section>
  );
}

export default function AlgorithmComparison({ pair, city, onDismiss }) {
  const dialog = useRef(null);
  const total = Math.max(pair.dijkstra.nodesExplored, pair.astar.nodesExplored);
  const [step, setStep] = useState(total);
  const [wantsPlayback, setPlaying] = useState(false);
  const playing = wantsPlayback && step < total;
  const objective = objectives[pair.astar.objective];
  const outcome = useMemo(() => routeOutcome(pair), [pair]);
  const drawing = useMemo(() => {
    const grid = pair.mode === "generated";
    const points = projectSearches(city, pair, WIDTH, HEIGHT);
    return { points, grid, layer: drawRoads(city, points, grid) };
  }, [city, pair]);

  useEffect(() => {
    const el = dialog.current;
    el.showModal();
    return () => el.close();
  }, []);

  useEffect(() => {
    if (!playing) return;
    const timer = setInterval(
      () => {
        setStep((n) => Math.min(total, n + Math.ceil(total / 120)));
      },
      Math.max(35, 4200 / total),
    );
    return () => clearInterval(timer);
  }, [total, playing]);

  return (
    <dialog
      ref={dialog}
      className="search-replay"
      aria-labelledby="replay-title"
      onCancel={(event) => {
        event.preventDefault();
        onDismiss();
      }}
    >
      <div className="search-toolbar">
        <button onClick={onDismiss}>
          <ArrowLeft size={15} /> Back to map
        </button>
        <span>
          {pair.mode === "generated" ? "Practice grid" : "Montréal"} ·{" "}
          {objective.label}
        </span>
      </div>
      <h2 id="replay-title">A* vs. Dijkstra</h2>
      <p className="search-takeaway">
        {searchSummary(pair)} {outcome}
      </p>
      <AlgorithmGuide inReplay />
      <div className="search-charts">
        <SearchPlot
          name="A*"
          explanation={objective.astar}
          result={pair.astar}
          color="#087f68"
          step={step}
          drawing={drawing}
        />
        <SearchPlot
          name="Dijkstra"
          explanation={objective.dijkstra}
          result={pair.dijkstra}
          color="#4c61b7"
          step={step}
          drawing={drawing}
        />
      </div>
      <div className="search-playback">
        <button
          className="btn btn-primary"
          onClick={() => {
            if (step === total) setStep(0);
            setPlaying(!playing);
          }}
        >
          {playing ? (
            <Pause size={15} />
          ) : step === total ? (
            <RotateCcw size={15} />
          ) : (
            <Play size={15} />
          )}
          {playing ? "Pause" : step === total ? "Replay" : "Play"}
        </button>
        <input
          type="range"
          aria-label="Search step"
          min="0"
          max={total}
          value={step}
          onChange={(e) => {
            setPlaying(false);
            setStep(Number(e.target.value));
          }}
        />
        <output>
          {step.toLocaleString()} / {total.toLocaleString()}
        </output>
      </div>
      <p>
        The dots show intersections the map checked. The dark line shows where
        you’d drive. Checking fewer places can save the computer work even when
        your drive takes just as long.
      </p>
      <p>
        Point {pair.astar.start} → {pair.astar.end} · Same traffic at{" "}
        {pair.simulationTimeSeconds.toFixed(1)} s. The replay slows the search
        down so you can follow it.
        {pair.mode === "montreal" && (
          <>
            {" "}
            ©{" "}
            <a
              href="https://www.openstreetmap.org/copyright"
              target="_blank"
              rel="noreferrer"
            >
              OpenStreetMap contributors
            </a>
          </>
        )}
      </p>
    </dialog>
  );
}
