export default function AlgorithmGuide({ inReplay = false }) {
  return (
    <details className="algorithm-guide">
      <summary>
        {inReplay
          ? "See how they choose between two streets"
          : "What’s the difference between A* and Dijkstra?"}
      </summary>
      <div>
        <p>
          Imagine you’re looking for the fastest way home. Your map can check
          two streets next. Which one should it try first?
        </p>
        <table aria-label="Example trip home in minutes">
          <thead>
            <tr>
              <th scope="col">Street</th>
              <th scope="col">To get there</th>
              <th scope="col">Est. time left</th>
              <th scope="col">Est. total</th>
            </tr>
          </thead>
          <tbody>
            <tr>
              <th scope="row">Oak</th>
              <td className="dijkstra-pick">2 min</td>
              <td>9 min</td>
              <td>11 min</td>
            </tr>
            <tr>
              <th scope="row">Park</th>
              <td>4 min</td>
              <td>3 min</td>
              <td className="astar-pick">7 min</td>
            </tr>
          </tbody>
        </table>
        <p>
          <b className="dijkstra-pick">Dijkstra checks Oak first.</b> You can
          reach it in just 2 minutes. It only counts the trip so far.
        </p>
        <p>
          <b className="astar-pick">A* (A-star) checks Park first.</b> It also
          estimates the rest of the trip. Going via Park looks quicker overall
          at 4 + 3 = 7 minutes.
        </p>
        <p>
          Checking a street doesn’t commit you to it. Both can still find the
          same way home.
        </p>
      </div>
    </details>
  );
}
