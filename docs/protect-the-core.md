# Protect the Core

Browser mode on `experiment/build-it-break-it`. The browser selects
`BuildBreak::Mode::protect_core`; the native app's classic mode keeps its original
20-block out-of-foundation scoring and UI.

## Play

Protect the glowing cyan cube on the central pedestal with 20 wooden blocks.
Click to stack, right-click to remove, drag to orbit, scroll to zoom. The center
column belongs to the core and cannot be built on. The starter defense gives a
two-high perimeter and a low wall facing the launcher.

After the defense settles, hand over the computer. The attacker has three shots
with adjustable direction, elevation and speed. The core is an actual dynamic
C++ rigid body, not an animation or a JavaScript scoring approximation.

The attacker wins as soon as the core's center moves more than 0.8 m from the
pedestal center along either horizontal axis, or falls below the pedestal top
(y = 1 m). Crossing the boundary latches the loss even if it returns. Missing or
nonfinite core transforms also count as displaced. If the core survives all
three six-second shots, the builder wins. Each round awards exactly one point.
Swap roles for round two; most points wins, equal points draws.

A short 0.35 simulation-second aftermath plays at 20% speed after core loss.
The actual rules run at the same fixed 120 Hz step. Reduced-motion preference
turns off slow motion, flashes and particles. The glowing core and an overhead
beacon keep the objective visible inside a wall. Impact sparks/flashes and short
synthesized sounds react to projectile/core velocity changes; particles are
cosmetic and capped at 96. The Sound button mutes audio; sound only starts after
an interaction. Web Audio failure does not prevent playing.

## Rebuild and scoring

At a result, **Rebuild this defense** restores the authored 20-block layout and
core, removes projectiles, resets shots and returns to build mode. It also rolls
back only the current round's point: the previous round's score remains intact.
The current round and player roles stay the same. Editing/undo then works normally.
Swap roles clears the layout for the other builder. New match clears all scores.
A failed stability check restores the layout and core without awarding a point.

## Checks

`tests/ProtectCoreTests.cpp` exercises reserved placement, exact loss boundaries,
latched defeat, scoring once, attacker/builder wins, retry score rollback in both
rounds, failed settling, nonfinite core positions, restart and a real-physics
starter/attack sequence. The same test runs natively and as wasm in browser CI.
`web/smoke.mjs` exercises exported browser controls, core rendering data, phase
gates, a full match and retry against the real wasm artifact.

Build/run/deploy instructions: [browser deployment](browser-deployment.md).
Sharing a URL lets others run the game; this remains local pass-and-play, not
network multiplayer. Native classic visuals have not been changed to core mode.
