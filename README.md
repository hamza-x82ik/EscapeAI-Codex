# ESCAPE THE AI
**You Can Run. It Can Think.**

A single-player maze escape game for the NUTECH Programming Fundamentals lab. Guide the cyan runner through three research sectors, collect the gold keys and leave through the green exit. The crimson hunter patrols the facility, spots movement along corridors and remembers where it last saw you.

## Play

| Control | Action |
| --- | --- |
| 1 / 2 / 3 | Select Easy, Medium or Hard on the title screen |
| Enter | Start, resume, continue or replay |
| WASD / arrow keys | Move one axis at a time. Tap to step or hold to travel. A turn pressed during a step can queue for the next open intersection. |
| P | Pause or resume |
| V | Toggle the hunter's calculated route and observation markers |
| R | Restart the entire run at the selected difficulty |
| Esc | Return to the main menu |

Click the canvas if the keyboard is controlling another element. Keyboard input is required for movement. The playfield scales to the desktop or laptop window. Switching away during play pauses the game.

## Rules

The Laboratory has two keys, the Research Facility has three and the Security Core has four. Each key earns 100 points and each escape earns 500. Capture costs a life and 100 points, down to zero. A run starts with three lives. Earlier keys stay collected after a capture. The hunter forgets its sightings and both actors return to their starting positions for a 1.5-second recovery. The clock measures active simulation time, excluding recovery, menus, results and pause. A perfect three-sector run earns 2,400 points.

## Publish from your GitHub account

1. Create the public repository `hamza-x82ik/EscapeAI-Codex`. Use `main` as its default branch.
2. In **Settings → Pages → Build and deployment → Source**, select **GitHub Actions**. If necessary, enable workflows in the repository's **Actions** tab.
3. Push the contents of this project folder to `main`, including the hidden `.github/workflows/deploy.yml`. The repository root should contain this README and CMakeLists.txt.
4. Open **Actions → Build and deploy Escape the AI**. The **build** job runs rules tests, compiles the game and validates the site files. The **browser-tests** job checks the same artifact in Chromium and Firefox alongside deployment. A failed step expands to show its log. Use **Run workflow → main** to start a fresh build manually.
5. When **deploy** succeeds, open its **github-pages** environment link. The expected address is <https://hamza-x82ik.github.io/EscapeAI-Codex/>.

The Ubuntu runner builds raylib 5.5 with Emscripten 3.1.74. The website consists of `index.html`, `escape.js` and `escape.wasm`. To integrate it into the future arcade, copy the whole generated site directory into `/escape-ai/` and link to that directory. Serve it over HTTP(S).

## Development and viva

- [AI algorithm and difficulty settings](docs/AI-ALGORITHM.md)
- [Programming Fundamentals in the code](docs/PF-CONCEPTS.md)
- [Viva questions and demonstration](docs/VIVA-GUIDE.md)
- [Tests, commands and verification status](docs/TESTING.md)

Gameplay and rendering live in [src/escape.cpp](src/escape.cpp). The [web shell](web/shell.html) handles loading, focus and canvas sizing. The game uses procedural graphics, a single-threaded browser callback and no external assets.

Build references: [raylib web guide](https://github.com/raysan5/raylib/wiki/Working-for-Web-%28HTML5%29), [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html), [GitHub Pages workflows](https://docs.github.com/en/pages/getting-started-with-github-pages/using-custom-workflows-with-github-pages).
