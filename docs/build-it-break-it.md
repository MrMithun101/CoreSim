# Build it / Break it — local prototype

On the experiment branch, the app opens in this mode by default. Explicit launch:

```sh
./build/coresim --scene build-break
```

On macOS, you can also double-click **Build it Break it.command** after building.
The launcher uses the adjacent shader directory, so it works regardless of the terminal working directory.

Two people take turns on one computer. No accounts or networking.

1. Player 1 builds, Player 2 attacks. Point at the foundation or an existing block in the 3D arena. A translucent green block shows the next placement; left-click to stack it. A red preview explains an invalid placement (outside the foundation, full budget, or eight-block column). A short right-click removes that column's top cube; right-drag still looks around. The 5×5 palette remains available as an alternative. A column supports up to eight cubes; the total budget is twenty. **Starter tower** fills the budget immediately; **Clear** starts over.
2. Place all twenty blocks, then choose **Test & switch to attacker**. Physics runs for three simulated seconds. If blocks have left the foundation or still have appreciable motion, the authored layout is restored for revision. This is a simple stability gate, not structural certification.
3. Hand over the computer. The attacker adjusts horizontal aim, elevation, and power at a fixed launcher. The dotted arc is a free-flight preview; collisions change the actual trajectory. Press **FIRE** for each of three shots.
4. Each shot runs for six simulated seconds, then pauses. After the third, the attack score is the number of original block centers outside the marked foundation (±2.75 m in X/Z). Projectiles and ground never count. This is a fixed observation window, not a guarantee that every object has stopped moving.
5. **Swap roles** starts a fresh build for Player 2 with the same budget. Player 1 attacks. Higher attack score wins; equal scores draw. **Play again** clears the match.

All twenty blocks are required to prevent a defender submitting an almost-empty structure. No changes to block dimensions, material, mass, or static status are exposed in this mode. Aim is limited to ±25°, elevation to 0–35°, and launch speed to 8–22 m/s. At most one shot is active; construction is locked after handover. Restart is explicit and clears both scores.

**Undo** or **Ctrl/Cmd+Z** reverses placement, removal, Clear, or Starter tower while building. Each palette action and each arena click is one undo step; history is limited to 128 edits and cleared between rounds/matches. Editing and undo are locked during the attack.

WASD and Q/E move the camera; right-drag looks around. **Reset camera** restores the overview. The usual R physics-reset shortcut is disabled here to avoid accidental score resets. **Back to Structural Lab** returns to the existing editor; its scene selector can reopen this game mode.

![Build phase](images/build-break.png)

![Attacker aiming](images/build-break-aim.png)

![Direct 3D placement preview](images/build-break-placement.png)

![Invalid placement feedback](images/build-break-placement-invalid.png)

## Match feedback

During an attack, the top HUD shows **Blocks outside / 20 — Live**, the shot number, a countdown, and a progress bar. Between shots it says **Ready for next shot**. The live count may fall if a block returns inside; only the count at the end of shot three becomes the saved attack score.

Orange outlines identify original blocks whose centers are currently outside the scoring boundary. They use the same boundary predicate as the counter and score; ground and projectiles are excluded. Outlines are a screen-space overlay and can appear through other geometry. No forces, materials, collision rules, budgets, or shot durations change.

The round-result card shows the locked score and **Swap roles — Round 2**. The final card shows both attack scores and the winner (or draw), with **Play again**. Both actions reset the camera and aim controls; swapping preserves the first attack score, while playing again clears the match. Pending attack scores are labelled pending rather than shown as completed zeroes.

![Live shot feedback](images/build-break-feedback-live.png)

![Round result and scored blocks](images/build-break-feedback-result.png)

## Limits

The placement ghost is a screen-space translucent overlay, not a physics body; it may appear through other geometry. Pointing at any face selects that column and adds/removes its top block.

This first prototype uses grid-stacked cubes with rigid-body contact, not joints or structural stress/fracture. No wind, earthquakes, online multiplayer, save/share, or browser deployment is included. Scoring and timing use simulation time, so a slow machine may take longer in wall time. The displayed trajectory ignores collisions and the projectile's radius.

## Validation

Validation on Apple Silicon: all 75 non-display CTest entries and all 9 display entries passed. The UI suite exercises placing/removing blocks, the starter tower, handover, and firing (covering direct placement, removal, undo, a full two-round match, visible scored-block outlines, role swap, and Play again).

`coresim_tests "Build break*"` exercises budgets, phase locks, input bounds, scoring boundaries, stability rejection, frozen handover, all six shots over a full two-round match, and restart through the real physics path.
