# Programming Fundamentals code map

Open `src/escape.cpp` and search for the symbols below.

| Concept | Where to look | Purpose |
| --- | --- | --- |
| Constants and types | Rows, Cols, settings, Session | Set array bounds, store integer counts, fractional time and Boolean flags. |
| Structures and parameters | Cell, Actor, advance | Group related fields. Passing Actor by reference updates the original actor. |
| 1D arrays | queue, steps, patrol, Route::cells | Store work in FIFO order, four directions, fixed destinations and calculated paths. |
| 2D arrays and nested loops | Session::map, loadLevel | Read row and column together to locate spawns, keys and exit. |
| Relational and logical operators | openCell, visible | Check bounds before indexing and combine wall, direction and range conditions. |
| Arithmetic | coord, tick | Interpolate positions, accumulate time and test squared contact distance. |
| If / else and decisions | observe | Use evidence, prior observations and timers to select the next target. |
| Switch and enumerations | confirm, loadLevel | Interpret Enter according to screen state and interpret map symbols. |
| For and while loops | shortest | Inspect four neighbors, process a queue and reconstruct a path. |
| Functions and return values | shortest, openCell | Produce a route or answer a yes/no question for a caller. |
| State management | Screen, Behavior | Separate the player's screen from the hunter's decisions. Paused games stop simulating. |

**Trace one expression.** If the runner is at x = 2 and its destination is x = 3, a movement fraction of 0.25 gives x = 2 + (3 − 2) × 0.25 = 2.25. Wall checks apply before starting the step. Capture checks use the interpolated position throughout the step.
