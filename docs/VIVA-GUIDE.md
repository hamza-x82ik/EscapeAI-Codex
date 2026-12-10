# Viva guide

## A one-minute demonstration

1. Select Medium, start the Laboratory and press V. Point out the gold patrol route.
2. Enter a clear row or column within seven tiles of the hunter. Watch its state and the cyan observation marker.
3. Turn behind a wall. Once the sensor samples again, the hunter searches around the marker. Compare the marker with your new position.
4. Pause with P and point to the timer. Resume, collect a gold key and show the updated counter. Both keys unlock this sector's exit.

## Questions to practice

**Why did you use BFS?** Every neighboring move costs one tile. BFS explores cells in increasing distance, so the first discovered route to the target is a shortest route.

**What does the queue store?** Grid coordinates. The front index selects the next cell to process and the end index selects the next free slot.

**What does a parent mean here?** The preceding cell on the route by which BFS first reached this cell. Following parents back reconstructs the route.

**Can two shortest routes exist?** Yes. The neighbor order up, right, down, left resolves ties consistently.

**How does the hunter lose you?** It checks for a clear row or column within range. When sight breaks, it retains your last observed cell and starts a timed search.

**How does prediction stay fair?** It estimates direction from successive sightings and considers only straight, walkable predictions. It never reads queued keyboard input.

**What keeps a capture from costing three lives?** The first contact leaves active play immediately. Recovery resets the actors and blocks further contact checks.

**What if the runner and hunter exchange tiles?** The game compares their interpolated positions at 120 updates per simulation second. They come within the capture radius before crossing.

**Why store layouts and a separate mutable map?** Playing removes keys from the working copy. A fresh run copies the original layout back.

**Why does the browser use a callback?** The browser schedules a frame and regains control afterward, so it can process input and redraw the page.

**Which statistic survives a sector transition?** Total time, score, difficulty and remaining attempts. The sector timer and local key count start again.
