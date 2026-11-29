> **Experiment branch: Build it / Break it.** The app now opens a local two-player
> block-building and projectile challenge. Twenty blocks, three shots, then swap roles.
> See [prototype controls and rules](docs/build-it-break-it.md).
> The original editor remains available through **Back to Structural Lab**.

# CoreSim Studio

A custom C++20 real-time physics sandbox and systems-performance laboratory. **CoreSim Studio** opens in **Structural Lab**, where a heavy steel sphere can knock down a tower of 24 independent wooden beams. Build experiments with collider-backed shapes, select and transform bodies in the viewport, edit physical properties, run the simulation, and save or load versioned scenes.

![Structural Lab in CoreSim Studio](docs/images/structural-lab.png)

```sh
cmake -S . -B build-studio -DCMAKE_BUILD_TYPE=Release -DCORESIM_WINDOW_TESTS=ON
cmake --build build-studio --parallel
./build-studio/coresim
```

Click **Launch sphere** to try the flagship experiment. To build your own, choose **sandbox** in the scene selector. See the [Studio guide](docs/studio.md), [sample scenes](scenes), and [redesign implementation report](docs/studio-redesign-report.md). No CUDA or HIP installation is required for Studio.

## Live Particle Lab

Run `./build-studio/coresim --scene particle-lab`. Choose 1K, 10K, or 100K particles, switch serial/worker-pool CPU integration during playback, and inspect frame history, last-tick time, CPU render submission, and particle-buffer memory. Reset replays the same seed. Particle Lab V2 adds equal-mass sphere collisions and container walls, naïve/spatial-hash switching, and paused inspection of occupied cells, candidate neighbors, and contact normals. Collision scenes render low-poly spheres in one instanced draw. Free flight retains the original CPU integration workload. See the [controls and measurement limits](docs/studio.md#particle-lab-v2).

## Same-host CPU/CUDA profiling

The [hardware study guide](docs/cuda-profiling.md) provides one reproducible command for correctness checks, separate upload/kernel/download timing and a same-machine CPU comparison. A [CPU-only rehearsal](benchmarks/results/particles-m21-cpu-rehearsal/report.md) demonstrates the format. Physical NVIDIA measurements remain pending.

## Optional NVIDIA CUDA particle backend

A Linux CUDA build can run the same seeded particle workload with `coresim_particle_runner --backend cuda` and compare its final state with the serial CPU reference. Inspect availability with `--cuda-info`. The default CPU build needs no CUDA installation. See the [build and hardware validation guide](docs/cuda-particles.md); physical GPU execution and profiling remain pending.

## Comparable CPU particle workload

A headless runner compares serial and persistent worker-pool execution on identical seeded particles at a fixed 1/120-second timestep. It checks all six position/velocity scalars after every tick, with verified 1K, 10K and 100K workloads. Run `./build-m18-release/coresim_particle_runner --particles 100000 --workers 4 --seed 7` after following the [build instructions and workload contract](docs/particle-workload.md). This runner checks correctness. For timing and memory measurements, see the [CPU particle baseline](docs/particle-cpu-baseline.md), including AoS/SoA comparisons, raw JSON/CSV trials and reproduction commands.

See the [revised CPU/GPU roadmap](docs/roadmap.md). The Studio editor is independent of these benchmark workloads.

## HIP compute foundation

Run the portable reference with `./build/coresim_gpu_demo --elements 1025`, or use `./build/coresim --gpu-demo vector-add --backend cpu`. Optional Linux ROCm builds expose `--backend hip` and `--info`; unavailable HIP produces a clear error without CPU fallback. See [build instructions, execution model and validation limits](docs/hip.md). No compatible GPU is available for device testing; no GPU performance result is claimed.

## Reproducible scenes

Launch seeded Stress Tower, Sphere Rain or Particle Storm scenes with automatic starting cameras and R-to-reset motion. The original collision demo remains available with `--scene collision-demo`; Structural Lab is the Studio default.

```sh
./build-release/coresim --scene stress-tower
./build-release/coresim --scene sphere-rain --objects 25000 --seed 7
./build-release/coresim --scene particle-storm --objects 25000 --seed 7
./build-release/coresim_scene_runner --scene stress-tower --steps 1200 --workers 4 > tower.csv
```

The headless runner uses exact 120 Hz ticks and records motion digests and collision counters. Particle Storm uses independent CPU bodies in a periodic volume, with no particle collisions or GPU compute. See [scene construction, count limits, controls and observed behavior](docs/demo-scenes.md).

## Rendering scalability

`Renderer` defaults to instanced rendering: the legacy path uses one draw per nonempty mesh type; the lit editor batches by mesh and finish for shadow and color passes. The retained individual path and deterministic 1,000/10,000/25,000-object benchmark compare draw counts, CPU submission, completed offscreen render time and derived FPS. See [the measured results and limits](docs/rendering-scalability.md); these exclude physics and presentation.

```sh
./build-release/coresim_render_benchmark --mode instanced --objects 25000
python3 benchmarks/render.py --binary build-release/coresim_render_benchmark --output /tmp/render-study
```

## Build and run

Requires CMake 3.25+, Git, GCC or Clang with C++20 support, and OpenGL 3.3. Linux is the primary target; macOS is also supported by the foundation. A graphical session is required for the interactive demo; physics benchmarks run headlessly; rendering benchmarks require a display/OpenGL context.

Ubuntu/Debian dependencies:

```sh
sudo apt-get update
sudo apt-get install build-essential cmake git xorg-dev libgl1-mesa-dev
```

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/coresim
```

The legacy collision-demo preset contains 50 spheres and 50 tilted, spinning boxes falling onto a static plane visualized by a slab. They bounce and settle from two initial layers. Press **R** to reset the dynamic bodies. Use **WASD** to move, **Q/E** to descend/ascend, and **hold right mouse** to look. Release right mouse to restore the cursor. Escape or the close button exits. Its title updates twice per second with simulation time, dropped physics time, average FPS, delta time, and the last completed frame duration. A shutdown summary appears on standard output. Vertical synchronization is enabled; frame duration includes presentation waiting and is not a rendering benchmark.

```sh
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --parallel
ctest --test-dir build-release --output-on-failure
./build-release/coresim
```

On macOS, install the Xcode command-line tools and CMake 3.25+ before using these commands. Apple's deprecated OpenGL implementation is sufficient for this foundation. HIP is optional and requires a separate Linux ROCm build; the default macOS build uses the CPU reference.

Presets `debug`, `release`, `asan`, and `tsan` use separate directories:

```sh
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug
./build/debug/coresim
```

## Worker pool

A reusable fixed worker pool supports job submission, shared completion groups, exception propagation, and draining shutdown. Idle workers block on a condition variable. The app supplies its pool to physics integration. Large body sets run in disjoint ranges and join before serial collision solving; the 100-body demo stays inline below the dispatch threshold. Graphics and profiler updates remain on the main thread. See [job-system API, lifetime rules, and stress tests](docs/jobs.md).

## Angular dynamics

World-space torque and angular velocity drive normalized quaternion orientations. Shape-derived inertia, oriented-box contacts and rotational/friction impulses use the same fixed-step pipeline. See [equations, solver limits and validation](docs/angular-dynamics.md).

## Parallel physics

Independent integration can use 1, 2, 4 or 8 workers with a configurable grain size and a retained serial baseline. The benchmark includes dispatch/wait costs, full free-flight ticks, shuffled storage and collision-dominated ticks. See [ownership rules, exact-equivalence tests and scaling results](docs/parallel-physics.md).

```sh
./build-release/coresim_parallel_benchmark --workload free-flight --bodies 100000 --workers 4
```

## Data-layout investigation

Measured AoS/SoA buffer experiments include gather and writeback costs. Direct dense traversal is available as an opt-in candidate; the original layout and lookup default are retained because full-physics measurements did not show a consistent improvement. See [data-layout results, methodology, and Linux perf workflow](docs/data-layout.md).

## Live CPU profiler

The interactive app shows an ImGui table for Frame, Physics, Broad Phase, Narrow Phase, Solver, Rendering, and Presentation. Each row tracks calls, total, average, minimum, and maximum milliseconds. Use **Collect samples** to pause/resume and **Reset statistics** to clear measurements. See [profiler timing boundaries and design](docs/profiler.md); these are CPU wall timings, not GPU timings.

## Collision benchmarks

```sh
./build-release/coresim --benchmark collision-naive --bodies 10000 --steps 10 --warmup 2 > naive-10000.csv
./build-release/coresim --benchmark collision-spatial --bodies 10000 --steps 10 --warmup 2 > spatial-10000.csv
```

The standalone `coresim_benchmark` accepts the same arguments and is available with `CORESIM_BUILD_APP=OFF`. See [BENCHMARKS.md](BENCHMARKS.md) for counter definitions, timing boundaries, workload limits, and measured results.

## Dependencies

CMake FetchContent downloads GLFW **3.4**, GLM **1.0.1**, Catch2 **3.7.1**, and Dear ImGui **1.91.9b**, pinned to verified immutable commits. GLFW provides window/context creation; Catch2 provides tests. GLM supplies matrix math; the generated GLAD loader is vendored with its license. Dear ImGui supplies the profiler panel and official GLFW/OpenGL backends. OpenGL comes from the platform. Upstream dependencies retain their own licenses. No physics engine or prebuilt engine systems are used.

Initial configuration requires network access. Alternatively, use installed CMake packages with `-DCORESIM_FETCH_DEPENDENCIES=OFF` (GLFW >=3.4, GLM >=1.0, and Catch2 3), plus `CORESIM_IMGUI_SOURCE_DIR` pointing to Dear ImGui 1.91.9b sources for application builds, or predownloaded sources with `FETCHCONTENT_SOURCE_DIR_GLFW`, `FETCHCONTENT_SOURCE_DIR_GLM`, `FETCHCONTENT_SOURCE_DIR_CATCH2`, and `FETCHCONTENT_SOURCE_DIR_IMGUI`. Linux defaults to GLFW's X11 backend. Warnings apply only to CoreSim targets. `-DBUILD_TESTING=OFF` omits Catch2 and tests.

## Tests

Default CTest checks frame/profiler timing, camera/transform/scene math, entity lifecycle and component storage, fixed-step physics, primitive contacts, collision response, resting stability, and CLI handling without opening a window. The CPU tests use explicit time inputs and never sleep. GLM is required even for headless scene tests. A build without any GLFW/OpenGL dependency is available:

```sh
cmake -S . -B build-headless -DCORESIM_BUILD_APP=OFF
cmake --build build-headless --parallel
ctest --test-dir build-headless --output-on-failure
```

To run the ImGui profiler rendering/control tests, OpenGL ownership, shader-failure, pixel/depth, and bounded window lifecycle tests:

```sh
cmake -S . -B build -DCORESIM_WINDOW_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/coresim --frames 120
```

Linux CI uses `LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a ctest --test-dir build --output-on-failure`, with `xvfb` installed. GitHub Actions covers GCC/Clang Debug/Release and headless sanitizers; its remote results must be checked after a push.

```sh
cmake --preset asan -DCORESIM_BUILD_APP=OFF
cmake --build --preset asan --parallel
ctest --preset asan
```

`CORESIM_SANITIZER=address` enables ASan plus UBSan; `thread` enables TSan separately on supported hosts; `none` is the default. These instrument CoreSim targets, not third-party code. TSan validates the existing job system and parallel physics; HIP builds use a separate configuration.

## Architecture

- `Application` owns `GlfwRuntime`, `Window`, `Renderer`, camera, and scene. Reverse destruction releases GPU resources before the context and runtime.
- `Window` handles native events, context setup, framebuffer size, and presentation. OpenGL rendering lives in `coresim_renderer`.
- `VertexBuffer`, `IndexBuffer`, `VertexArray`, and `Shader` are noncopyable, movable RAII owners. Shader compilation/link failures include file paths and driver diagnostics.
- `World` owns stable entity IDs and packed transform, mesh-reference, demo-spin, rigid-body, and collider components. Destruction invalidates stale IDs and removes components.
- `Renderer` borrows a const World and draws entities with both mesh and transform components. It owns shared GPU geometry; camera and CPU scene state remain outside the renderer.
- `PhysicsSystem` integrates gravity, acceleration, and forces using semi-implicit Euler, advances quaternion orientation from angular momentum, then resolves supported contacts using rotational normal/friction impulses and penetration correction. `FixedStepper` runs at 120 Hz with bounded catch-up; renderer and physics borrow World without owning each other’s state.
- `FrameTimer` uses a steady clock. Delta is start-to-start; frame duration covers event processing through buffer swap. FPS averages completed frames over elapsed runtime.

See [spatial-hash design](docs/spatial-hash.md), [collision geometry and solver limits](docs/collisions.md), [physics and timestep policy](docs/physics.md), [entity storage and lifecycle](docs/entities.md), [camera/scene design and controls](docs/scene.md) and [renderer design](docs/renderer.md) for ownership contracts, the draw pipeline, shader paths, and testing rationale. Format C++ files with the checked-in `.clang-format` configuration.

Shaders are copied into the build directory and found independently of the working directory. Rebuild and restart after changing them. For a relocated executable or custom shaders:

```sh
./build/coresim --shader-dir /absolute/path/to/shaders
```

See [verification notes](docs/verification.md) for actual local results and commands. The screenshot above is an actual framebuffer capture, not an illustration or performance benchmark.

**Remaining in Milestone 21:** run the prepared hardware study on an NVIDIA GPU and report the observed errors and end-to-end comparisons.
