# How the hunter thinks

## Finding a route

Each open cell is a node with up to four neighbors. Moving to any neighbor costs one step. In `shortest`, a fixed-size queue holds cells in discovery order. The first cell removed is the oldest queued cell. The search therefore finishes every one-step option before any two-step option. The first discovery of the target has minimum step count.

Marking a cell visited **when it enters the queue** prevents duplicates. Its parent stores which neighbor discovered it. The function walks these parents backward from the target, then reverses the list. An empty route means the start already equals the goal, an endpoint is invalid, or the goal is unreachable. The queue can hold every map cell once. Time and memory grow proportionally to the number of grid cells.

## Sensing and deciding

The sensor samples the actors' last reached tiles. They must share an unobstructed row or column inside the configured range. A wall or a corner breaks contact. The hunter finishes any step already underway.

| State | Decision |
| --- | --- |
| Patrol | Cycle between fixed key locations, the exit and the runner's original spawn. Key collection leaves the original waypoints intact. |
| Chase | Route toward the most recently observed player cell. |
| Search | After losing sight, target the last observed cell, then probe adjoining open cells. Reacquisition takes priority. The search expires after the configured time. |
| Intercept | Compare consecutive visible observations to estimate direction. Look ahead along passable cells. Select a prediction only if the route there is shorter than going via the observation and following the player. |

For example, a runner moving toward the hunter allows the hunter to aim for a meeting cell. A runner moving straight away along an isolated corridor offers no shortcut. After contact breaks, the next sighting starts a fresh direction estimate.

| Difficulty | Base hunter speed (tiles/s) | Sight (tiles) | Sample interval (s) | Search (s) | Prediction (tiles) |
| --- | ---: | ---: | ---: | ---: | ---: |
| Easy | 2.65 | 5 | 0.46 | 2.5 | 0 |
| Medium | 3.35 | 7 | 0.29 | 4 | 2 |
| Hard | 4.05 | 10 | 0.15 | 6 | 4 |

Hunter speed gains 0.12 tiles/s per completed sector. Runner speed is 5.4 tiles/s. These are configured speeds. Finishing movement steps on a 120 Hz simulation tick rounds tile travel times up to the next tick.

## Inspecting the decision

Press **V**. Gold segments trace the stored route from the moving hunter to its planned destination. The gold ring marks the endpoint. The cyan ring marks the last sighting. A new sighting can update the state before the hunter reaches the next tile and replans its physical route. The overlay is off when a run starts.
