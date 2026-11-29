# Build it / Break it — local prototype

On the experiment branch, the app opens in this mode by default. Explicit launch:

```sh
./build/coresim --scene build-break
```

On macOS, you can also double-click **Build it Break it.command** after building.
The launcher uses the adjacent shader directory, so it works regardless of the terminal working directory.

Two people take turns on one computer. No accounts or networking.

1. Player 1 builds, Player 2 attacks. Click the 5×5 foundation palette to stack identical wooden cubes. Right-click a cell to remove the top cube. A column supports up to eight cubes; the total budget is twenty. **Starter tower** fills the budget immediately; **Clear** starts over.
2. Place all twenty blocks, then choose **Test & switch to attacker**. Physics runs for three simulated seconds. If blocks have left the foundation or still have appreciable motion, the authored layout is restored for revision. This is a simple stability gate, not structural certification.
3. Hand over the computer. The attacker adjusts horizontal aim, elevation, and power at a fixed launcher. The dotted arc is a free-flight preview; collisions change the actual trajectory. Press **FIRE** for each of three shots.
4. Each shot runs for six simulated seconds, then pauses. After the third, the attack score is the number of original block centers outside the marked foundation (±2.75 m in X/Z). Projectiles and ground never count. This is a fixed observation window, not a guarantee that every object has stopped moving.
5. **Swap roles** starts a fresh build for Player 2 with the same budget. Player 1 attacks. Higher attack score wins; equal scores draw. **Play again** clears the match.

All twenty blocks are required to prevent a defender submitting an almost-empty structure. No changes to block dimensions, material, mass, or static status are exposed in this mode. Aim is limited to ±25°, elevation to 0–35°, and launch speed to 8–22 m/s. At most one shot is active; construction is locked after handover. Restart is explicit and clears both scores.

WASD and Q/E move the camera; right-drag looks around. **Reset camera** restores the overview. The usual R physics-reset shortcut is disabled here to avoid accidental score resets. **Back to Structural Lab** returns to the existing editor; its scene selector can reopen this game mode.

![Build phase](images/build-break.png)

![Attacker aiming](images/build-break-aim.png)

## Limits

This first prototype uses grid-stacked cubes with rigid-body contact, not joints or structural stress/fracture. No wind, earthquakes, online multiplayer, save/share, or browser deployment is included. Scoring and timing use simulation time, so a slow machine may take longer in wall time. The displayed trajectory ignores collisions and the projectile's radius.

## Validation

Validation on Apple Silicon: all 75 non-display CTest entries and all 9 display entries passed. The UI suite exercises placing/removing blocks, the starter tower, handover, and firing (305 assertions across the UI suites).

`coresim_tests "Build break*"` exercises budgets, phase locks, input bounds, scoring boundaries, stability rejection, frozen handover, all six shots over a full two-round match, and restart through the real physics path.
