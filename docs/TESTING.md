# Verification

## Checks run in the project workspace

An independent flood-fill over the literal layouts reached every passage, including every key, both spawn positions and the exit. The audit checked row widths, closed boundaries and unique spawns and exits.

| Sector | Dimensions | Walkable cells reached | Required keys |
| --- | --- | ---: | ---: |
| Laboratory | 17 × 13 | 105 / 105 | 2 |
| Research Facility | 21 × 15 | 149 / 149 | 3 |
| Security Core | 25 × 17 | 204 / 204 | 4 |

Clang's frontend parsed the C++11 rules and test translation unit using the existing C++ headers. Node parsed the browser smoke-test script. The local legacy compiler failed at startup. This workspace has no Emscripten SDK and its shell could not resolve GitHub to fetch build dependencies. Executing the C++ suite, compiling WebAssembly and playing the browser build remain pending the first workflow run. Map reachability alone does not establish play balance.

## Automated checks in GitHub Actions

1. Compile and run `tests/rules.cpp` against the actual rules in `src/escape.cpp`. Tests compare BFS lengths against an independent frontier traversal, check route adjacency, invalid endpoints and an isolated exit, and exercise a visible intercept followed by loss of contact, search and patrol.
2. Simulate collection, locked and unlocked exits, the three-sector progression, final victory and replay. Cross actors on a single edge to check capture priority, one-life deduction, preserved keys, recovery, zero-bounded score and Game Over. Simulate patrol steps across all nine difficulty/sector combinations.
3. Build the web target on Ubuntu. Require nonempty HTML, JavaScript and WebAssembly, then check the generated JavaScript syntax and compile the WebAssembly module in Node. Deployment requires this build job to pass.
4. Download the same Pages artifact in the **browser-tests** job and serve it over HTTP in a nested directory. Chromium and Firefox check movement, pause, resume, focus loss, canvas bounds and browser errors. This job runs alongside deployment and reports browser failures with the browser name and failing interaction.

To run the rules suite on a Linux machine with a C++ compiler:

```sh
g++ -std=c++11 -Wall -Wextra -pedantic tests/rules.cpp -o /tmp/escape-tests
/tmp/escape-tests
```

To reproduce the web build on Linux with the pinned SDK active:

```sh
emcmake cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
python3 -m http.server 4173 --directory build
```

Open `http://localhost:4173/site/`. The workflow contains the SDK setup and browser test commands.

## Manual acceptance pass after deployment

- In Chrome, Edge and Firefox, start each difficulty. Try held keys, taps, quick reversals, buffered turns and all four walls of an intersection. Resize the window and check the HUD and controls.
- For each sector, touch the locked door twice, collect its final key, then reach the exit. Confirm one 500-point award, the correct level time and cumulative statistics. Play a full Hard run to assess balance.
- Use V, gain line of sight and turn a corner. The last-sighting ring should stay at the observed tile. Compare the gold route with the hunter's next step. Toggle the overlay again.
- Approach the hunter head-on. Confirm one lost attempt, a countdown, preserved keys and recovery at spawn. Exhaust all three attempts. Retry, pause, restart, return to the menu and replay.
- Change tabs during a chase. Returning should show pause and preserve positions and time. Repeated restarts should restore two keys in the Laboratory, zero score and three attempts.
- Check the browser console and Network panel for errors, including missing assets under the repository subpath.
