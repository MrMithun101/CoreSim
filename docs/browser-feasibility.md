# Browser feasibility: Build it, Break it

The experiment reuses CoreSim's actual C++ game and rigid-body physics in
WebAssembly. A JavaScript WebGL 2 renderer and HTML interface replace the desktop
GLFW/OpenGL/ImGui shell. The native application is unchanged.

## Run the artifact

Download `coresim-browser` from the `browser-feasibility` GitHub Actions run on
`experiment/build-it-break-it`. Extract its files into `build-web`, then:

```sh
python3 -m http.server 8080 --bind 127.0.0.1 --directory build-web
```

Open <http://localhost:8080>. Do not open index.html directly: wasm requires HTTP.
Stop the server with Ctrl+C. No account, backend service, API key, or isolation
headers are needed. The public playtest is now at https://coresim-playground.vercel.app.

## Compile

Install and activate Emscripten **4.0.10** using the
[official SDK instructions](https://emscripten.org/docs/getting_started/downloads.html).
With CMake 3.25+, Python 3 and Node installed, from the repository root:

```sh
source /path/to/emsdk/emsdk_env.sh
emcmake cmake -S web -B build-web -DCMAKE_BUILD_TYPE=Release
cmake --build build-web --parallel 2
node web/smoke.mjs build-web/coresim.mjs
python3 -m http.server 8080 --bind 127.0.0.1 --directory build-web
```

GLM uses the native project's pinned revision. An offline build can supply
`-DFETCHCONTENT_SOURCE_DIR_GLM=/path/to/glm`.

## Play

Click a foundation cell or block to stack; green/red previews indicate legal or
blocked placement. Right-click removes a column's top block. Drag to orbit and
scroll to zoom. Undo, Clear, Starter tower and Reset camera are available.

Place all 20 blocks, then switch to attacker. The same three-second stability
check rejects unstable builds. Adjust direction, elevation and speed; the dotted
arc previews free flight without collisions. Fire three shots, each resolved for
six simulation seconds. Amber blocks and the live counter show bodies outside
the foundation. The last shot locks the score. Swap roles, play round two, rematch.

## Boundaries

- Shared C++ sources: BuildBreak, World, rigid bodies, angular integration,
  spatial hash, collision detection/resolution, sleeping and profiler.
- Fixed steps at 1/120 second, no worker pool. Each animation callback accepts at
  most 100 ms (12 ticks); hidden tabs pause. Slow devices take longer in wall time
  to resolve shots rather than accumulating an unbounded backlog.
- Embind exposes state, guarded actions, camera rays and packed transforms.
  Physics and scoring are not reimplemented in JavaScript.
- Simple lit WebGL 2 cubes/spheres; no native shadows/materials/debug overlays,
  full Studio interface, GPU physics or large benchmarks. Out-of-bounds blocks
  are tinted amber rather than outlined. Pixel ratio is capped at two.
- The dashboard reports animation cadence and CPU time spent in wasm tick calls.
  These are indicative playtest metrics, not GPU timing or a standardized
  native/browser performance comparison.
- Desktop mouse controls; no touch-specific UI, networking or persistence.
  Reload resets the match. Context loss disables controls and asks for reload.
- CI compiles wasm and tests a complete two-round match in Node before uploading
  static files. Browser input/rendering validation is a separate manual check.

## Feasibility result (December 7, 2026)

Go for a small desktop-browser playtest. The Emscripten build and WebAssembly
match tests passed in GitHub CI and locally in Node. An actual 1280x720 in-app
browser playthrough verified direct placement, right-click removal, undo, camera
drag/reset, stable handover, six shots, role swap, the 8-8 result and rematch.
No warning/error console entries were captured. The live readout was around
60 FPS, with sampled physics readouts around 0.7-1.3 ms during the small match.
This is one environment, not a benchmark or cross-browser claim. The five static
files total 170,804 bytes uncompressed, including the 122,640-byte wasm module.

Chrome, Firefox, Safari and lower-end/mobile hardware need separate testing
before public release. Next: browser compatibility and usability playtests,
then continued public playtesting. See browser-deployment.md for current coverage.

[Successful browser build and tests](https://github.com/MrMithun101/CoreSim/actions/runs/47893685929).
The SDK build ran in CI because this Mac had less than 1 GB free; only the small
static artifact was downloaded locally.
