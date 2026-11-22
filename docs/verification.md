# Verification

## Studio redesign — November 6, 2026

The [implementation report](studio-redesign-report.md) records the five staged checkpoints, native rendering captures, 83-test display-enabled Release run, and saved-scene replay evidence. In the Structural Lab sample, the unlaunched tower stayed within 0.025 m of its authored poses; 23 of 24 beams moved over a metre after two simulated seconds of projectile interaction. The existing CPU and GPU benchmark suites remain separate. CUDA/HIP hardware validation is still pending.

## Milestone 21 preparation — November 6, 2026 (hardware validation pending)

Code checkpoint `4cbac0a` adds optional same-stream CUDA event intervals and a single executable for same-host CPU and CUDA batch measurements. All backends start from identical seeded host input, discard warmup, time a complete host-to-host batch, and verify every final scalar outside timing. The study requires enabled, passing CUDA tests before hardware trials and publishes only validated results. CPU rehearsal must be explicitly selected.

All 58 local headless Release tests passed, including the profiler CLI and rehearsal/export test. The latter rejects a hardware study on a CPU-only build without publishing results, exercises both CPU backends at 1K/10K/100K, and checks report labeling and output-directory protection. Checkpoint `7e76ca0` retains the [30-trial CPU rehearsal](../benchmarks/results/particles-m21-cpu-rehearsal/report.md) from clean source with zero observed CPU error and null device timings. The sandbox did not expose the CPU model string during that rehearsal; the metadata records architecture and this limitation.

The [implementation run](https://github.com/MrMithun101/CoreSim/actions/runs/42333823696) passed the four Linux compiler/display jobs, ASan/UBSan, repeated ThreadSanitizer checks and NVCC compilation. Its HIP build succeeded, but the rehearsal metadata lookup failed because Git rejected the container-mounted checkout ownership. CI-only commit `83db5e6` scoped the safe-directory exception to that checkout and test process; the [corrected HIP integration job](https://github.com/MrMithun101/CoreSim/actions/runs/42334144158/job/128287143681) passed without weakening study provenance checks.

The [offline NVCC job](https://github.com/MrMithun101/CoreSim/actions/runs/42333823696/job/128286124472) compiled the CUDA timing instrumentation with NVIDIA 12.6.85/GNU 13.3.0, linked the profile executable and hardware suite, and passed all 16 selected hardware-independent checks. This is build evidence only. No NVIDIA device, GPU numerical error, event duration, end-to-end GPU time, speedup or crossover has been measured. Milestone 21 remains open until the [hardware session](cuda-profiling.md) runs and its real results are reviewed.

## Milestone 20 — Optional CUDA particle integration — November 6, 2026

Code checkpoint `687b91d` adds a C++20 CUDA batch API and the `cuda` backend in the existing particle runner. It preserves the constant-acceleration-v1 input layout, timestep, acceleration and update order. The default configuration still requires no CUDA toolkit. Explicit CUDA requests do not fall back to CPU. The batch returns a complete final state or reports failure; its provisional numerical comparison checks every component against an untimed serial CPU replay. See the [CUDA setup, ownership and validation guide](cuda-particles.md).

All 56 local headless Release CTest entries passed in a fresh CPU-only build on Apple Silicon. The expanded particle suite passed 1,473 assertions in 11 cases. Local checks covered absolute and relative tolerances and nonfinite data, rejection of invalid inputs and device options, CPU-only status and explicit unavailable-backend failures. A 100K-particle CPU comparison still matched exactly after every tick. Unsupported macOS CUDA configuration and device-test registration without the required backend/test build were rejected.

The [code CI run](https://github.com/MrMithun101/CoreSim/actions/runs/42332519334) passed all eight jobs: CUDA and HIP compilation, GCC/Clang Debug/Release with display coverage (81 tests in Linux Release), ASan/UBSan and repeated concurrency tests under ThreadSanitizer.

The [offline CUDA CI job](https://github.com/MrMithun101/CoreSim/actions/runs/42332519334/job/128282014030) used NVIDIA NVCC 12.6.85 and GNU 13.3.0 on Ubuntu 24.04. It compiled `CudaParticles.cu` for compute capability 8.0, linked the actual runner and opt-in hardware-test executable, and passed all 14 registered hardware-independent particle/inspection tests selected by the job. The hardware suite is deliberately not registered on the hosted runner.

**Device execution is unverified.** No compatible NVIDIA machine is available. The linked hardware suite is intended to test 1K/10K/100K batches and block boundaries, input preservation, repeated execution, overflow handling and device restoration. Compilation and CPU tests do not establish those device behaviors, measured numerical errors or CUDA speedups. Milestone 21 requires an actual NVIDIA GPU for validation and profiling.

## Milestone 19 — CPU particle measurement baseline — November 6, 2026

Code checkpoint `ee1c254` adds serial and pooled SoA execution alongside the existing AoS baseline. Both share a checked integration kernel and joined range dispatcher. Every benchmark verifies its final state against an untimed serial AoS replay. Local Release passed all 54 headless CTest entries; the particle suite passed 1,448 assertions in eight cases. The particle and JSON/CSV export suites also passed in a separate ASan/UBSan build. Local tests cover exact per-tick equivalence, reset, overflow rollback, empty and uneven partitions, warmup-independent final state and export semantics.

The [code CI run](https://github.com/MrMithun101/CoreSim/actions/runs/42329219315) passed all seven jobs: GCC/Clang Debug/Release with display coverage (79 tests in Linux Release), ASan/UBSan, HIP compilation, and repeated concurrency/particle tests under ThreadSanitizer.

Study checkpoint `358b086` publishes the [report and chart](particle-cpu-baseline.md) and [raw evidence](../benchmarks/results/particles-m19). The clean Apple M1 Release binary ran 120 fresh-process trials (24 configurations, five repetitions). All trial outputs passed full final-state verification. The JSON/CSV records, all 24 grouped medians, displayed table values and executable hash were independently cross-checked. The memory data distinguishes process peak RSS from owned vector capacity; no GPU, collision or full-frame measurement is claimed.

## Milestone 18 — Comparable Particle Workload — November 6, 2026

Code checkpoint `44b3aaf` implements the revised compute-first Milestone 18: a standalone particle state/integrator, deterministic initialization, serial and persistent worker-pool CPU paths, a headless correctness runner and concurrency/error-path tests. Documentation checkpoint `bc13548` records the workload contract, revised roadmap and reproducible validation runs. Studio live configuration is deferred; the existing Particle Storm is not treated as an equivalent workload because it uses different motion/boundary rules.

The [code checkpoint CI](https://github.com/MrMithun101/CoreSim/actions/runs/42252113993) passed all seven jobs: GCC/Clang Debug/Release with 78 display-enabled CTest entries, headless ASan/UBSan, HIP compilation, and ThreadSanitizer. The concurrency job repeats the existing jobs/parallel-physics suites ten times and the new particle suite three times. The inspected GCC log reports only the pre-existing `Profiler.hpp` shadow warning; no new particle-code warnings were emitted.

All 53 headless local CTest entries passed in fresh Release, Debug and ASan/UBSan builds. The particle suite passed 1,369 assertions across six test cases; its 13 CTest entries cover the suite, 1K/10K/100K comparison runs, independent serial/parallel commands and invalid CLI inputs. No CoreSim compiler warnings or sanitizer diagnostics were emitted locally. Existing upstream GLM CMake deprecation warnings remain.

Independent analytical tests validate the semi-implicit Euler equations for 120 fixed ticks. CPU parity checks every scalar after every tick across small/uneven partitions, pools with 1/2/4 workers and the three requested workload sizes with three workers. Failure checks cover numerical overflow, nonfinite inputs, closed-pool admission and nested-worker calls; failed steps leave current state and tick count unchanged. Reset/replay, stable initialization bit patterns and full-state comparison are also covered.

Twelve additional Release runs compared 1K, 10K and 100K particles at seed 7 for 120 ticks with 1, 2, 4 and 8 workers. Every per-tick comparison was exact. For each count, the final digest matched across all four worker counts. [Retained commands/results](../benchmarks/results/particles-m18/verification.txt) include the binary SHA256 and host metadata. No timings or speedups were measured; the digest is diagnostic and does not replace full-state comparison.

Local verification used Apple Silicon/macOS, CMake 3.31.6 restored under `/tmp/coresim-m18-tools`, and fresh `build-m18-release`, `build-m18-debug` and `build-m18-asan` directories with `CORESIM_BUILD_APP=OFF`. Pinned Catch2/GLM sources were restored under `/tmp/coresim-m18-deps`; Debug/ASan use separate build trees with source overrides. Graphical regression coverage is provided by CI. See [the workload contract](particle-workload.md) and [revised milestones](roadmap.md).

## Milestone 17 — CoreSim Studio — October 14, 2026

Checkpoint `59b5549` adds the Studio shell, four-scene selector and headless simulation-session owner. Integration `11e7d26` adds actual UI interaction tests, the Sandbox CLI alias and the illustrated Studio guide. This is the revised Studio roadmap's Milestone 17; GPU particle integration is deferred to Milestone 23.

The [Studio checkpoint CI](https://github.com/MrMithun101/CoreSim/actions/runs/38614333043) passed all seven jobs: GCC/Clang Debug/Release display tests, ASan/UBSan, repeated ThreadSanitizer concurrency tests and HIP compilation. The [final integration CI](https://github.com/MrMithun101/CoreSim/actions/runs/38614670552) for `11e7d26` also passed all seven jobs. CI retains the pre-existing `Profiler.hpp` parameter-shadow warning.

All 65 local CTest entries passed in Release, Debug and ASan/UBSan. The new headless session tests passed 56 assertions in three cases. The UI suite includes clicks on Pause, Single step, Reset, Resume and all four scene choices; it renders the actual scene and panels into a depth-enabled framebuffer. No local CoreSim compiler/linker warnings or sanitizer diagnostics were emitted; the existing upstream GLM CMake deprecation warning remains.

Session checks cover pause without catch-up, one-tick manual advancement, fractional-time reset, preserved pause state, repeated scene replacement, particle/rain gravity changes, worker-backed stepping, invalid transition rollback and initial-motion restoration. Scene construction is transactional, and controls apply only between joined physics updates. Reset/selection discard the control frame and the following elapsed interval so rebuild time cannot advance the new simulation. Scene changes load preset defaults; existing CLI overrides continue to configure the initial scene.

The documented `--scene sandbox --frames 3` launch exited cleanly. Sandbox is the original 100-body mixed collision demo, not an object editor. The [Studio framebuffer capture](images/studio-m17.png) was visually inspected for readable controls, visible geometry and profiler separation. Both panels use the existing ImGui context; keyboard/mouse capture continues to gate camera input. The profiler starts collapsed and retains cumulative samples across scene changes.

Local builds reused `build-m14-release`, `build-m14-debug` and `build-m14-asan` with pinned dependency sources in `/tmp/coresim-m14-deps`, followed by full CTest runs. See [Studio controls and transition semantics](studio.md). No live configuration, algorithm toggles, debug overlays or new performance claims are included in this milestone.

## Milestone 16 — October 14, 2026

Checkpoint `1297975` adds the optional Linux AMD HIP vector-add backend, CPU reference, runtime/device inspector, headless executable and CoreSim command dispatch. `cae8afe` adds the ownership/execution guide and a device-restoration regression. The default build requires no ROCm installation. HIP requests fail explicitly when unavailable; no CPU fallback is used.

All 65 local CTest entries passed in Release, Debug and ASan/UBSan, including the existing display and concurrency suites. The new CPU/backend/CLI suite passed 58 assertions in four cases. Builds emitted no CoreSim compiler/linker warnings or sanitizer diagnostics. Existing upstream GLM CMake deprecation warnings remain. Local tests cover input preservation, empty input, block-boundary sizes through 1,048,579 elements, nonfinite/overflow rejection, malformed CLI arguments and unavailable-backend errors. Configuration checks reject HIP on this Mac and device-test registration without a HIP build.

The portable demonstration with 1,048,579 elements reports `backend=cpu`, `verified=true`, checksum `-1570.25`. This is a correctness diagnostic, not a timing measurement. Local builds reused `build-m14-release`, `build-m14-debug` and `build-m14-asan` with pinned dependency sources in `/tmp/coresim-m14-deps`; each was rebuilt and its full CTest suite run. The host is Apple M1/macOS with AppleClang 21 and no HIP compiler or compatible GPU.

The [foundation checkpoint CI](https://github.com/MrMithun101/CoreSim/actions/runs/38605694922) passed all seven jobs, including GCC/Clang Debug/Release display tests, ASan/UBSan, ten repetitions of both concurrency suites under ThreadSanitizer, and real HIP compilation. The [final code CI](https://github.com/MrMithun101/CoreSim/actions/runs/38605952422) for `cae8afe` also passed all seven jobs.

The [final HIP compile job](https://github.com/MrMithun101/CoreSim/actions/runs/38605952422/job/115996755593) passed using the pinned official ROCm 6.3.3 Ubuntu 22.04 image, CMake 3.31.6 and HIP Clang 18. It compiled `VectorAdd.hip`, linked the demo and device-test executable, and passed all 39 headless CPU integration CTest entries. No GPU-source compiler warnings were emitted. The container's older GCC emits an existing `Profiler.hpp` parameter-shadow warning; this is unrelated to the GPU implementation. The job does not expose a GPU and does not register the device suite.

**Hardware execution remains unverified.** The user has no GPU machine available. The real device test binary is compiled in ROCm CI, but device tests are registered only with `CORESIM_HIP_DEVICE_TESTS=ON`; enabling them without a working GPU fails. No kernel execution, GPU memory-cleanup behavior, device-restoration success or GPU performance claim follows from compilation. See [HIP setup, memory transfers, launch geometry, synchronization and validation limits](hip.md). Milestone 17 particle GPU integration is not included.

## Milestone 15 — October 13, 2026

Scene checkpoint `ba7a4a6` adds seeded Stress Tower, Sphere Rain and Particle Storm construction, count validation, starting cameras, reset snapshots and a headless exact-tick scene runner. The existing collision demo remains the default. Particle Storm uses independent collider-free CPU bodies and a serial periodic-boundary pass after integration joins. No HIP/GPU compute is included.

The [scene checkpoint CI](https://github.com/MrMithun101/CoreSim/actions/runs/38492336174) and [final integration CI](https://github.com/MrMithun101/CoreSim/actions/runs/38492801483) for `bb6b9d4` each passed all six jobs: GCC/Clang Debug/Release with display tests, headless ASan/UBSan, and ten repetitions of both concurrency suites under ThreadSanitizer.

All 56 local CTest entries passed in Release, Debug and ASan/UBSan. Builds emitted no CoreSim compiler/linker warnings or sanitizer diagnostics; GLM's existing upstream CMake deprecation warnings remain. The CPU suite passed 383,959 assertions in 63 cases. The renderer passed 160 assertions in 13 cases (163 with optional named-scene image capture). Display tests launch each new scene, compare both rendering paths, and verify visible geometry from each starting camera. Actual framebuffer captures were visually inspected and saved in `docs/images`. CLI tests reject invalid names, counts, seeds and duplicate options before initialization.

New unit tests cover deterministic construction, seed changes, exact reset of linear/angular motion and loads, serial/worker trajectory equality, particle wrapping without collisions, and missing/deleted entities. The 256-box tower and 2,500-sphere rain ran for ten simulated seconds; 25,000 spheres ran for two seconds and 25,000 particles for ten seconds. All motion remained finite. Tower minimum center height was 0.498825 and final maximum linear speed was 0.067648. Sphere Rain exhibited transient floor penetration; its measured limits are documented rather than treated as a continuous-collision guarantee. Serial replays of both 25,000-object workloads matched every row except the worker-count field.

All 5,286 diagnostic rows, exact commands, binary hash and extrema are retained in [scene verification traces](../benchmarks/results/scenes-m15). These traces describe fixed-tick behavior and do not support a new performance claim. See [scene construction, cameras, controls, reset and solver limits](demo-scenes.md). No Milestone 16 work is included.

## Milestone 14 — October 13, 2026

Baseline checkpoint `c965703` adds an isolated rendering benchmark and serial comparison runner. Instancing checkpoint `2dfd015` adds streamed per-mesh matrix attributes, retained CPU/GPU capacities, one indexed instanced call per nonempty mesh type, actual submission counters and a selectable individual-draw reference. The interactive renderer defaults to instancing. GPU resources remain context-bound RAII owners; scene/physics ownership is unchanged.

The [instancing checkpoint CI](https://github.com/MrMithun101/CoreSim/actions/runs/38418019842) and [final integration CI](https://github.com/MrMithun101/CoreSim/actions/runs/38418762186) for `375a3a2` each passed all six jobs: GCC/Clang Debug/Release with software-rendered display tests, headless ASan/UBSan, and ten repetitions of both concurrency suites under ThreadSanitizer.

All 38 local CTest entries passed in Release, Debug and ASan/UBSan, including both benchmark modes with mixed geometry, invalid CLI inputs, renderer/UI tests and the window smoke test. The final added cross-batch depth regression was then rechecked in all three renderer builds: 148 assertions in 12 cases each. Builds emitted no CoreSim compiler/linker warnings or sanitizer diagnostics. GLM's existing upstream CMake deprecation warning remains. Renderer tests compare complete images and cover growth to 1,200 mixed objects, buffer moves, mutation, shrink, missing/destroyed components, mesh changes, zero-size targets, and overlapping meshes at distinct depths.

On the Apple M1 host, the baseline retained 270 measured rows and the paired cube/mixed studies retained 1,080 rows across 36 comparison invocations. All counts, timings and exact final image checksums passed the runner's validation. Counts were 1,000, 10,000 and 25,000; each mode/count/geometry used three trials with ten warmup and thirty measured frames. See [all measurements, machine metadata and interpretation](rendering-scalability.md). These are completed offscreen rendering measurements with no physics, presentation or UI; derived FPS is not full-application FPS. No GPU timer-query or hardware-counter claim is made.

No Milestone 15 demo-scene work is included.

## Milestone 13 — October 12–13, 2026

Core checkpoint `0577bb7` adds shape-derived principal/world inertia tensors, torque and offset forces, normalized quaternion integration with world angular momentum, oriented box manifolds and rotated broad-phase bounds, angular normal impulses, and Coulomb contact friction. The [checkpoint CI run](https://github.com/MrMithun101/CoreSim/actions/runs/38341401469) passed all six compiler/display/sanitizer jobs. The final integration tilts/spins demo boxes, restores angular state on reset, prevents animation from overwriting rigid-body orientation, and extends concurrency/state checks to angular motion.

The integration commit `a9854f6` also passed [all six CI jobs](https://github.com/MrMithun101/CoreSim/actions/runs/38342192117).

All 28 local CTest entries passed in Debug, Release and ASan/UBSan. Final builds emitted no CoreSim compiler/linker warnings. The CPU suite passed 378,798 assertions in 58 cases; parallel physics passed 1,196,243 assertions in seven cases; the existing jobs suite passed 36,129 assertions in ten cases. The renderer passed 71 assertions across nine cases with image capture (70 without capture), including actual framebuffer changes from applied torque. The captured initial scene was visually inspected and saved as `docs/images/angular.png`; it is not a performance measurement.

A separate headless ThreadSanitizer build passed five consecutive runs of each concurrency suite without race reports. Angular tests cover mass/shape inertia changes, rotated tensors, torque/force-at-offset response, normalized orientation, 20 seconds of asymmetric free rotation with bounded momentum/energy error, analytical frictionless corner impact, two-body momentum transfer, material validation, sliding/spin friction, tilted/skew box geometry, rotated planes, angular reset and invalid inputs. The existing five-second 100-box floor and ten-second mixed-demo stability checks pass. Seeded broad-phase tests now use rotated geometry, and serial/parallel plus naive/spatial checks compare angular state as well as linear state.

A final regression covers the largest finite SAT overlap: the first valid axis must select a contact feature even when its depth equals the initial maximum. The updated Release CPU suite passed 378,802 assertions in 59 cases. Temporary dependency cleanup prevented rebuilding Debug/ASan locally for this final fix; the [final code CI run](https://github.com/MrMithun101/CoreSim/actions/runs/38415713690) for `ea23d55` passed all six jobs, including GCC/Clang Debug/Release display tests, ASan/UBSan, and ten ThreadSanitizer repetitions of each concurrency suite.

Current collision/layout/parallel CSV schemas (3/2/2) were exercised; historical packed experiments reject angular motion/torque. Earlier performance data remains historical. See [angular equations, ownership, numerical tolerances and limits](angular-dynamics.md). No Milestone 14 rendering-scalability work is included.

## Milestone 12 — October 12, 2026

Core checkpoint `d3ce3dd` adds synchronous parallel integration through the fixed worker pool, disjoint bounded body ranges, a configurable grain/inline fallback, admission-failure draining, and worker-side nesting rejection. The [checkpoint CI run](https://github.com/MrMithun101/CoreSim/actions/runs/38339137908) passed all six jobs: GCC/Clang Debug/Release with display tests, headless ASan/UBSan, and ten repetitions of both concurrency suites under ThreadSanitizer. The application now supplies its pool; its small demo remains inline. The [integration CI run](https://github.com/MrMithun101/CoreSim/actions/runs/38339935480) for `c807680` also passed all six jobs, including ten ThreadSanitizer repetitions of each concurrency suite.

All 28 CTest entries passed locally in Debug, Release and ASan/UBSan, including the display suites and valid/invalid benchmark CLI cases. Final builds emitted no CoreSim compiler/linker warnings. The parallel suite passed 750,385 assertions in seven cases; the existing job suite passed 36,129 assertions in ten cases and the CPU suite passed 244,947 assertions in 46 cases. A separate local ThreadSanitizer build passed five repetitions of both concurrency suites with no race reports. Tests cover exact per-body equivalence across 1/2/4/8 workers and both traversal modes, supported contacts under both broad phases, structural churn between ticks, range bounds, missing/static bodies, exceptions, closed/concurrent shutdown, inline fallback and nested-worker rejection.

The headless Release scaling studies retain 21,250 measured rows across 425 invocations, plus 60 pre-change baseline rows. Every formal scaling row passed workload/timing checks and exact serialized state-checksum/collision-counter comparison against other configurations. All trial medians, raw min/max values, commands, compiler/revision/binary metadata and machine details are retained in the [parallel-physics report](parallel-physics.md). Measured benefits apply to independent integration/free-flight workloads; collision-dominated ticks show little total improvement. The report includes small-scene overhead, grain-size tradeoffs, heterogeneous cores, observed variability and limits of cache/bandwidth/false-sharing inferences. No hardware-counter evidence or general frame-rate improvement is claimed.

Physics still joins before serial collision solving, profiler updates and rendering. No Milestone 13 angular dynamics work is included.

## Milestone 11 — October 12, 2026

Core checkpoint `f43f12d` adds a fixed worker pool with blocking FIFO admission, sealed completion groups, shared state lifetime, exception propagation after sibling completion, and draining shutdown. The application owns a pool that joins before scene/graphics teardown; physics, rendering, and profiling remain single-threaded.

The core checkpoint passed Linux CI. The [integration CI run](https://github.com/MrMithun101/CoreSim/actions/runs/38322238047) for `a83ca23` passed all six jobs: GCC/Clang Debug/Release with display tests, headless ASan/UBSan, and ten consecutive ThreadSanitizer stress runs on macOS.

All 18 CTest entries passed locally in Debug, Release, and ASan/UBSan. The final job suite passed 36,129 assertions in ten cases; its final added group-isolation/non-standard-exception case was rechecked in all three builds. The existing CPU suite remains 244,947 assertions in 46 cases. Final builds emitted no CoreSim compiler/linker warnings or sanitizer diagnostics.

A separate headless Apple Clang ThreadSanitizer build instrumented both the jobs library and test executable. The final concurrency suite passed ten consecutive CTest runs with no race reports (log: `/tmp/coresim-m11-tsan-final.log`, temporary local evidence). CI adds the same repeated job suite on `macos-latest`, alongside the existing Linux compiler and ASan/UBSan matrix. Sanitizers exercise schedules rather than proving correctness.

Stress cases include 12,000 unique jobs at each of one/two/four workers, six concurrent producers, multiple waiters, concurrent submit/shutdown and shutdown/shutdown races, group sealing races, exception propagation, queued-work destruction, repeated wakeups/pool lifecycles, blocked unrelated groups, worker blocking-call rejection, descendant submission, and completion after callable capture release. A 60-second test timeout bounds deadlock failures. Idle workers use a condition-variable predicate, with no polling or spin loop. Constructor resource-exhaustion cleanup is implemented but resource exhaustion was not deliberately induced.

See [job-system contracts and usage](jobs.md). No parallel-physics throughput claim or Milestone 12 work is included.

## Milestone 10 — October 9, 2026

Experiment checkpoints `56eda63` and `ccac0f4` passed Linux CI. The [final integration CI run](https://github.com/MrMithun101/CoreSim/actions/runs/37967997169) for `571db77` passed all five jobs: GCC/Clang Debug/Release with display tests and headless ASan/UBSan. The final decision retains lookup traversal and the existing component layout in production: dense traversal improved isolated integration but did not show a consistent complete-physics benefit in two measured runs. AoS/SoA work buffers remain experimental because total gather/integrate/scatter costs exceeded the reference.

Debug, Release, and ASan/UBSan each passed all 17 local CTest entries, including six layout/full-physics CLI modes, malformed-input handling, the existing collision benchmarks, profiler controls, renderer, and window smoke tests. The CPU suite passed 244,947 assertions in 46 cases. Final builds emitted no CoreSim compiler/linker warnings or sanitizer diagnostics. New coverage checks per-body integration equivalence across ordered/shuffled joins and structural churn, static and missing-transform bodies, invalid timesteps/nonfinite outputs/dynamic planes, exact full-physics agreement during contacts, and read-only entity identity with mutable values in the dense visitor.

The integration comparison retained 6,400 measured rows. Initial and repeated complete-physics comparisons retained another 3,200 each; all 12,800 passed workload/state-checksum validation. Every raw row, command, compiler/machine/revision metadata, median/min/max summary, and the adoption decision is preserved in [the data-layout investigation](data-layout.md). These are synthetic mixed-body steady-state workloads, not general engine throughput guarantees. No samples or unsuccessful comparisons were discarded.

This host is macOS and has no Linux perf tool. Cycles, instructions, cache misses and branch misses were not measured; the report documents reproducible Linux perf commands and their process-wide measurement limits without claiming hardware-counter improvements. No Milestone 11 threading work is included.

## Milestone 9 — October 9, 2026

Profiler core checkpoint `97bce30` passed Linux CI. The [integration CI run](https://github.com/MrMithun101/CoreSim/actions/runs/37948569857) for `5afa810` passed all five jobs: GCC/Clang Debug/Release with the new ImGui display tests and headless ASan/UBSan. UI integration `5afa810` adds pinned Dear ImGui 1.91.9b with official GLFW/OpenGL3 backends, live inclusive CPU statistics, collection pause/resume, and reset. The headless configuration does not fetch or link ImGui.

Debug, Release, and ASan/UBSan each passed all ten local CTest entries. The CPU suite passed 189,122 assertions across 42 cases. Final builds emitted no CoreSim compiler/linker warnings or sanitizer diagnostics. Deterministic tests cover aggregation, invalid samples, nested scopes, exception unwinding, reset/enable generation boundaries, clock-read avoidance when disabled, and unchanged profiled/unprofiled physics results.

The display test passed 28 assertions (29 with optional image output), checking framebuffer content, GL errors, repeated context creation/destruction, and actual pause/resume/reset actions through ImGui input events. Its framebuffer capture was visually inspected and saved as `docs/images/profiler.png`; it uses synthetic timing samples, not benchmark results. Existing renderer and application smoke tests also passed. The interactive 120-frame diagnostic run recorded 120 Frame/Rendering/Presentation samples and 132 Physics/Broad Phase/Narrow Phase/Solver samples, matching its fixed-tick count, with zero dropped physics time. This was execution/instrumentation verification, not a controlled performance measurement.

See [profiler design and timing boundaries](profiler.md). CPU wall time is inclusive; rendering reports CPU submission rather than GPU execution, and the separate presentation row includes VSync/driver waiting. Statistics are cumulative since reset and refreshed at 4 Hz. No worker-thread profiling or Milestone 10 layout optimization is included.

## Milestone 8 — October 9, 2026

Spatial-hash implementation checkpoint `aa1de03` passed Linux CI. The [integration CI run](https://github.com/MrMithun101/CoreSim/actions/runs/37946921675) for `8bdfcee` also passed all five jobs: GCC/Clang Debug/Release with display tests and headless ASan/UBSan. Raw results are preserved in `7fbf018`. Integration checkpoint `8bdfcee` adds schema-2 metrics, explicit naive/spatial benchmark modes, configurable cell size, a paired-contact workload, and a reproducible comparison runner.

Debug, Release, and ASan/UBSan each passed all nine local CTest entries, including renderer and window smoke tests. The CPU suite passed 189,098 assertions in 39 cases. Builds emitted no CoreSim compiler/linker warnings or sanitizer diagnostics. New tests cover exhaustive-contact containment for seeded mixed primitives, negative coordinates and touching boundaries, three cell sizes, unique sorted candidates, repeated queries, planes, large/huge-coordinate fallbacks, missing transforms, and rebuilds after component mutation. A 600-tick mixed demo comparison requires exact agreement between naive and spatial contact counts, positions, and velocities. Benchmark tests validate both modes, CSV fields, cell-size parsing, candidate reduction, and paired contacts.

The Release comparison ran 24 invocations (three trials per mode across four workloads), two warmup and ten measured ticks each. All 240 measured rows passed the runner's workload/counter checks. Actual results, untrimmed raw CSV, metadata, methodology and limits are in [BENCHMARKS.md](../BENCHMARKS.md). No performance thresholds are asserted in unit tests.

## Milestone 7 — October 8, 2026

The [integration CI run](https://github.com/MrMithun101/CoreSim/actions/runs/37869015935) for `33fc965` passed all five jobs: GCC/Clang Debug/Release with software-rendered display tests, and headless ASan/UBSan including the standalone benchmark. Implementation checkpoints are `ac328fc` (batched enumeration/metrics) and `33fc965` (CLI/CSV); `8cca3cd` preserves the actual raw measurement results.

Debug, Release, and ASan/UBSan each passed all eight local CTest entries, including renderer and window smoke checks. The CPU suite passed 54,605 assertions across 34 cases. Final builds emitted no CoreSim compiler or linker warnings. New tests cover batch-boundary pair counts, per-tick counter reset, eligibility filtering, correction rechecks, strict benchmark CLI parsing, CSV row contents and timing validity, and output failures. CTest exercises both standalone and application benchmark entry points without opening a window.

The actual Release benchmark ran 1,000, 5,000, and 10,000 bodies sequentially for two warmup and ten measured ticks each. Every measured row was checked against N(N−1)/2 candidates/checks and zero contacts. Raw CSV, machine metadata, timing definitions, limitations, and measured summaries are in [BENCHMARKS.md](../BENCHMARKS.md). Performance was measured separately from sanitizer/display test runs.

## Milestone 6 — October 8, 2026

Commits `836b3f6` (detection), `250a4a7` (response), and `837571a` (demo/rendering) passed Linux CI. The [integration run](https://github.com/MrMithun101/CoreSim/actions/runs/37867746105) passed GCC/Clang Debug/Release with software-rendered display tests and the headless ASan/UBSan job.

Debug, Release, and ASan/UBSan builds passed all five local CTest entries without CoreSim compiler warnings or sanitizer diagnostics. The CPU suite passed 54,513 assertions in 30 cases. The renderer suite passed 67 assertions in eight cases (68 when optional scene-image output was enabled). Counts include earlier milestones and are not a coverage percentage.

Primitive tests cover separated/touching/overlapping spheres and AABBs, contained boxes, coincident sphere centers, translated planes, reversed normals, unsupported pairs, constructor validation, and collider lifecycle. Response tests cover restitution, equal-mass momentum, separating contacts, inverse-mass correction, static and missing-body colliders, plane restrictions, and resting spheres. The 100-box floor workload ran five simulated seconds; the mixed 100-body two-layer demo ran ten seconds, with all dynamic bodies remaining supported and near rest within the recorded test tolerances. These are correctness workloads, not performance benchmarks or arbitrary-stack stability claims.

OpenGL tests include curved sphere silhouette coverage, the existing depth/lifecycle checks, and the mixed scene capture. The actual capture was visually inspected and saved in `docs/images/collisions.png`. A separate 360-frame demo run was used for execution/shutdown verification. UI keyboard/mouse/reset limitations remain as documented for earlier milestones.

The solver is discrete and all-pairs, with no friction, CCD, rotated boxes, sphere/box, or box/plane support. The visible AABB floor supports boxes; a colocated invisible plane supports spheres. Details are in `collisions.md`.

## Milestone 5 — October 8, 2026

Commits `b920e44` (CPU physics) and `204cf3d` (application integration) passed Linux CI. Both integration runs completed successfully; the [recorded run](https://github.com/MrMithun101/CoreSim/actions/runs/37834311413) covers GCC/Clang Debug/Release with software-rendered display tests plus headless ASan/UBSan.

Debug, Release, and ASan/UBSan builds passed all five local CTest entries without CoreSim compiler warnings or sanitizer diagnostics. The CPU suite passed 53,700 assertions in 20 cases; the renderer suite passed 63 assertions in seven cases. Counts include prior milestone tests and are not coverage percentages.

New tests check the semi-implicit discrete solution, gravity and inverse-mass force response, static and missing-transform handling, force accumulation/clearing, rigid-body lifecycle, invalid state handling, fixed-step remainders, stall time accounting, and reset behavior. Two seconds at 30/60/144 render FPS produce identical 240-step states; irregular frame durations also produce 240 steps. A GPU readback test confirms that physics-updated positions change rendering without renderer-owned simulation state.

A separate 240-frame application run exited normally and reported 260 physics ticks and 0.275308 seconds of dropped physics time. The nonzero dropped time demonstrates the configured stall policy being exercised; this run is not a performance benchmark or a claim of real-time simulation during overload. R-key edge detection was not manually verified; the reset operation itself is covered by CPU tests, including stale-ID safety. Collision handling and angular dynamics remain absent.

## Milestone 4 — October 8, 2026

Commits `40bb5a6` (storage) and `f311ebf` (integration) passed Linux CI. The [integration run](https://github.com/MrMithun101/CoreSim/actions/runs/37832701304) passed all five jobs: GCC/Clang Debug/Release with software-rendered display tests and headless ASan/UBSan.

Debug, Release, and ASan/UBSan builds passed all five local CTest entries on the macOS/Apple Clang environment below. No CoreSim compiler warnings or sanitizer diagnostics were reported. The CPU suite passed 53,042 assertions across 12 cases; the renderer suite passed 59 assertions across six cases. Most CPU assertions come from the deterministic lifecycle reference-model test; the count is not a coverage percentage.

New tests cover generation invalidation and slot reuse, repeated destruction, component attachment/replacement/removal, packed-pool compaction, const access, cleanup of all component types, and 6,000 fixed-seed lifecycle operations checked against a reference model. Demo animation remains valid after deletion, missing transforms, and adding a static entity. GPU readback verifies transform-only invisibility, rendering after mesh attachment, hiding/restoring a removed transform, removal after destruction, and an empty replacement entity.

All configurations passed the window smoke test with the entity-backed 64-cube scene. Display tests require desktop access as before. Generation exhaustion is guarded but not practically exercised to its limit. IDs remain scoped to their originating World; cross-World misuse is a documented precondition, not a detected error. No new physics behavior or performance claims were added.

## Milestone 3 — October 8, 2026

On the same macOS/Apple Clang environment described below, Debug, Release, and ASan/UBSan builds passed all five CTest entries with no CoreSim compiler warnings or sanitizer diagnostics. The CPU suite passed 307 assertions across eight cases; the renderer suite passed 50 assertions across five cases (51 with scene image capture enabled).

New checks cover camera movement and timestep independence, diagonal speed, view/projection behavior, pitch limits, transform composition, deterministic 64-object initialization, quaternion normalization over 1,000 updates, independent object rendering, and rendered output after camera motion. The multi-object framebuffer capture was visually inspected and saved as `docs/images/scene.png`.

The interactive application ran and exited cleanly after 2,427 frames. The desktop automation tool could not attach to the command-line GLFW executable, so live WASD/mouse/cursor-focus behavior was not verified through UI automation. Movement/look math and its effect on rendered output were tested independently. This distinction remains relevant for manual testing.

GitHub Actions passed the baseline commit `d84e2b8` and camera-math commit `622d2bc`, including Linux GCC/Clang Debug/Release display tests and the headless ASan/UBSan job. The scene integration commit `4e2b7b4` also passed all five Linux jobs: GCC and Clang in Debug/Release with software-rendered display tests, plus headless ASan/UBSan ([CI run](https://github.com/MrMithun101/CoreSim/actions/runs/37729629798)). Local verification used the same pinned dependency checkouts as milestone 2.

## Milestone 2 — October 8, 2026

Environment: macOS arm64, Apple Clang 21.0.0 (`clang-2100.1.1.101`), CMake 3.31.6. GLFW 3.4 and Catch2 3.7.1 use the commits recorded in `cmake/Dependencies.cmake`; GLM 1.0.1 was added at commit `0af55ccecd98d4e5a8d1fad7de25ba429d60e863`. GLAD provenance is recorded in `third_party/glad/README.md`.

| Configuration | Configure / build | CTest | CoreSim diagnostics |
| --- | --- | --- | --- |
| Debug | Passed | 5/5 passed | No compiler warnings |
| Release | Passed | 5/5 passed | No compiler warnings |
| Debug + ASan/UBSan | Passed | 5/5 passed | No compiler warnings or sanitizer diagnostics |

GLM 1.0.1 emits CMake deprecation warnings about its upstream minimum CMake policy version. These are configuration warnings, not compiler warnings in CoreSim. They are not suppressed globally.

The timing suite passed 17 assertions in four cases. The renderer suite passed 44 assertions in four cases (45 in the Debug capture run, which additionally checks image output). Tests cover ownership moves and replacement deletion, missing shader files, compilation and link failures, uniform lookup, actual color/depth output, changed pixels with rotation, depth ordering with a disabled-depth control, zero-size drawing, and viewport updates. Every configuration also passed CLI help, invalid frame-count rejection, and the five-frame window test.

The actual rendered framebuffer was captured and visually inspected; `docs/images/cube.png` shows the result. A separate 120-frame application run from `/tmp` confirmed that the default shader lookup works outside the repository and that the application shuts down normally. No performance claims are derived from frame timing in these short runs.

Display tests ran with macOS desktop access outside the tool sandbox. The milestone 1 sandboxed window test had timed out due to denied macOS desktop services; this is why display access is required. Headless timing/CLI tests need no desktop.

Not verified here: GCC/Linux execution, remote GitHub Actions, TSan, or manually pressing Escape/clicking the native close button. Sanitizers instrument host-side CoreSim targets, not dependencies or the graphics driver. The default network FetchContent path was not used for these builds: source overrides referenced the exact pinned upstream checkouts.

## Reproduce the local setup

CMake is installed temporarily in `/tmp/coresim-build-tools`; source checkouts are in `/tmp/coresim-deps`.

```sh
cd /Users/mithunselvananthan/Documents/ChatGPT/CoreSim
export PATH="/tmp/coresim-build-tools/bin:$PATH"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DCORESIM_WINDOW_TESTS=ON \
  -DFETCHCONTENT_SOURCE_DIR_GLFW=/tmp/coresim-deps/glfw \
  -DFETCHCONTENT_SOURCE_DIR_CATCH2=/tmp/coresim-deps/catch2 \
  -DFETCHCONTENT_SOURCE_DIR_GLM=/tmp/coresim-deps/glm
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
./build/coresim
```

For Release substitute `build-release` and `-DCMAKE_BUILD_TYPE=Release`. For sanitizers substitute `build-asan`, keep Debug, and add `-DCORESIM_SANITIZER=address`.

Optional framebuffer capture from the renderer test:

```sh
CORESIM_TEST_IMAGE=/tmp/coresim-cube.ppm ./build/coresim_renderer_tests
```

The temporary tools/checkouts may be removed by the OS. For long-term use install CMake normally, then use the README's commands in a fresh build directory to fetch dependencies into that directory.

## Milestone 1 history

Before the renderer was added, Debug, Release, and ASan/UBSan builds passed all four then-existing CTest checks, including a five-frame window test. The project was recreated at the user's request after the original directory was removed. Git was reinitialized on `main`. The user subsequently requested frequent commits and pushes; the completed baseline and camera math were committed and pushed to `main` at the supplied GitHub repository.


## Particle Lab V1 — 2026-11-21

- Added a `particle-lab` Studio scene backed directly by the existing contiguous AoS particle simulation, with zero acceleration and a fixed 120 Hz timestep. Default 10K; UI presets 1K/10K/100K; CLI seed/count are retained by Reset.
- Serial/worker-pool switching preserves state. Reset and presets restart paused. No particle ECS entities are allocated. One instanced cube draw uses a dedicated color shader, with reusable matrix storage.
- Local Apple Silicon Release build: `build-particle-lab` (a clean build, because the older build directory stalled on file reads). The full CTest suite passed **84/84** tests. The Particle Lab session regression passed **159 assertions**: all three counts, exact every-tick CPU parity across repeated backend switches, paused and live playback, reset, invalid counts, missing-pool rejection, and leaving the scene.
- Native UI tests additionally verify all three preset buttons, the actual backend dropdown, state preservation, pause/step/reset, 100K rendered objects in one draw (6,400,000 matrix-upload bytes), visible pixels outside the controls, and no OpenGL errors. The expanded UI suite passed again after those final interaction checks were added.
- [Screenshot](images/particle-lab.png) is a native offscreen UI-test capture, not benchmark evidence. Live tick timing includes dispatch/join; CPU render submission includes matrix preparation/upload/draw submission, not GPU execution. Particle-buffer capacity excludes rendering and worker allocations.
- No CUDA/HIP execution, particle collisions, automatic speedup claims, or benchmark-export UI is introduced by this stage.


## Particle Lab V2 — 2026-11-21

- Added opt-in CPU sphere collisions to `ParticleSimulation`; standalone benchmark configurations remain free flight. Studio defaults to spatial hashing. Both algorithms produce sorted canonical contacts and use the same serial equal-mass impulse/overlap solver and container-wall response.
- Release build completed with no compiler warnings. Full local suite: **84/84 CTest entries passed**. Additional native UI checks passed after expanding the tests to switch actual algorithm dropdown rows, reject naïve mode at 100K without changing state, verify 499,500 naïve candidates at 1K, preserve state when switching back, frame a contact, and verify red contact/normal pixels outside the control panels.
- Core regressions compare immutable contact snapshots across three concentrated random seeds and negative cell boundaries, test coincident centers, check momentum/restitution/separating contacts/walls, compare exact naïve-serial versus spatial-worker-pool trajectories on every one of 40 ticks, and check finite bounded positions for 100K particles. Session tests cover mode limits, seeded reset and preserved state/ticks. Rejected collision ticks retain committed state.
- [100K overview](images/particle-collisions.png) and [contact inspection](images/particle-contact-inspection.png) were captured from the native renderer/UI and visually inspected. These captures are not benchmark trials or speedup claims. The close-up shows actual overlapping particles, selected-neighbor cells, and a contact normal.
- Limits: collision detection/response are serial; integration alone uses the worker pool. Single-pass discrete collision response has no CCD or guaranteed dense-stack convergence. Overlays are paused, cached, x-ray inspection with explicit display caps. GPU hardware validation, collision benchmark export and measured speedups remain pending.
