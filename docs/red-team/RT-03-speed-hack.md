# RT-03 — Speed hack via the engine frame budget

| | |
|---|---|
| **ID** | RT-03 |
| **Target** | `gAppManager::targettimestep` (GlistEngine frame limiter) |
| **Severity** | Medium: breaks any time-based scoring/leaderboard and makes the game trivial |
| **Attacker skill** | Low–medium (one int64 memory write) |
| **Tools** | `cheats/score_trainer` (`speed`) |
| **Status** | ✅ Reproduced on 2026-12-15 (real game, 59 → 183 FPS). Open: to be fixed by delta-time physics + Phase 2 checks |

## 1. Summary

The game's physics are **frame-based**: every update moves things a fixed number of
pixels per frame (`cspeed = 6`, `cdy += 1`, hazard `dy += 0.65`, …) with no
delta-time scaling. The engine runs the update + draw once per loop and caps the
loop rate. So **game speed is exactly the frame rate.** Raise the FPS and the whole
game — cat, fish, bombs — runs faster in real time.

The frame rate is capped by a single value. GlistEngine's loop:

```cpp
// gAppManager::loop()
tick();                                  // one update + draw
if (!usewindow || !window->vsync) {      // vsync is false by default here
    double sleepTime = (targettimestep - (now - starttime)) / 1e9;
    if (sleepTime > 0) preciseSleep(sleepTime);
}
```

`targettimestep` is `AppClockDuration(1'000'000'000 / (targetframerate + 1))`, i.e.
a **64-bit nanosecond budget** of `1e9 / 61 = 16393442 ns` (~61 FPS). Shrink that
value in memory and the per-frame sleep shrinks, the FPS cap rises, and the game
speeds up proportionally.

## 2. Root cause

1. **No delta time.** Movement is per-frame, so FPS directly controls game speed.
   (A correct fix multiplies movement by `deltatime`, so speed is frame-rate
   independent — this is also just good engine practice.)
2. **vsync is off by default**, so the cap is the software sleep, driven entirely by
   one editable number.
3. **The timing value is plain writable memory**, like any game variable.
4. **The client measures its own time.** Nothing compares frame count against a
   trusted wall clock.

## 3. The attack

`targettimestep` is a distinctive `int64` (`16393442`), so a single 8-byte scan
finds it — no filtering needed. The trainer's `speed` command does exactly this:

```text
> speed 3          # scan int64 for 16393442, write 16393442/3
  Found 1 frame-budget value(s) (= 16393442 ns).
  Set frame budget to 5464480 ns ... ~3.0x speed (FPS cap ~183).
> speed 1          # restore 16393442 (~61 FPS)
```

With `speed 3` the cat, fish and bombs all move ~3× faster; a lower-than-1
multiplier (e.g. `speed 0.3`) gives slow motion, which makes dodging trivial.

**Verified (mechanism):** a test harness that mimics the engine loop (cap frames
with the same `1e9/61` ns int64 budget) was sped up live: `speed 4` shrank the
budget to `4098360 ns` at the one matching address and its measured FPS rose from
~43 to ~79, then `speed 1` restored it and the FPS fell back. The exact `16393442`
value matched **exactly one** address, so the scan is clean.

### Evidence: real game, 2026-12-15

Debug overlay (`H`) before the hack — the FPS cap holds at ~60:

![Before: FPS 59](img/rt03-before-59fps.webp)

After `speed 3`, the FPS cap tripled and the whole game ran ~3× faster — fast
enough to clear every fish in seconds:

![After: FPS 183](img/rt03-after-183fps.webp)

**59 → 183 FPS is ~3.1×**, matching `speed 3`. One int64 write to the engine's
frame budget controlled the entire game's speed.

## 4. Impact

- Trivializes the game (slow motion) or lets a bot play very fast.
- Breaks any **time-to-complete** leaderboard — the central reason we need a
  server-side clock, not the client's.
- Generalizes to classic **time hooking** (`QueryPerformanceCounter`,
  `timeGetTime`): here we edited the budget directly; the same effect is reachable
  by hooking the clock the limiter reads (see RT-05, injection).

## 5. Recommended fixes (Blue Team)

| Fix | Stops | Phase |
|---|---|---|
| **Delta-time physics**: scale movement by `deltatime` so speed is FPS-independent | The whole class of frame-rate speed hacks | 2 (game) |
| Sanity-check frame time: flag sustained FPS far above the cap | Raised FPS cap | 2 |
| Compare frame count vs. an independent wall clock (`GetSystemTimeAsFileTime`) each second; flag large drift | Time hooking **and** budget edits | 2 |
| Server-side: time a round by server-received timestamps, never the client's reported duration | Everything client-side | 4 |
