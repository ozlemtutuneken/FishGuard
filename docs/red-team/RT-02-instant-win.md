# RT-02 — Instant win via `gamestate` memory edit

| | |
|---|---|
| **ID** | RT-02 |
| **Target** | `gCanvas::gamestate` (`src/gCanvas.h`) |
| **Severity** | High: the win condition can be forced, skipping all gameplay |
| **Attacker skill** | Very low (builds directly on RT-01) |
| **Tools** | `cheats/score_trainer` (`peek`, `poke`, `setoff`) |
| **Status** | ✅ Reproduced on 2026-12-15 (real game). Open: to be fixed by the Phase 2 state/integrity defenses |

## 1. Summary

The game's current screen is held in a plain `int gamestate` (0 = MENU, 1 = PLAYING,
2 = WON). In the object it sits **4 bytes after `score`**, because the two `int`
members are declared back-to-back and the `static const` values between them take
no instance memory. Once RT-01 has located the score, the attacker reads its
neighbor, sees `1` (PLAYING), and writes `2` (WON). The game jumps straight to the
win screen with no fish caught.

```cpp
int score;                       // found in RT-01
static const int GAME_MENU = 0;  // no memory
static const int GAME_PLAYING = 1;
static const int GAME_WON = 2;
int gamestate;                   // score_address + 4
```

## 2. Root cause

1. **Plaintext state.** `gamestate` is a raw int with no protection.
2. **Adjacent to a known address.** After RT-01, its location is score + 4; no new
   scan is needed.
3. **Client is authoritative over the win.** `update()` sets `GAME_WON` only after
   checking every fish, but nothing re-checks that the win was *earned* — the state
   variable alone decides what is drawn.

## 3. Reproduction (own trainer)

With the game running and the score already found via `hunt` (see RT-01):

```text
> hunt 10            # find the score first (RT-01)
  ... FOUND the score at 0x...
> peek <score_addr> 2 # look at the score and its neighbor
  0x...   (+0) = 20    # score
  0x...+4 (+4) = 1     # gamestate = PLAYING
> setoff 4 2           # write gamestate = WON, 4 bytes after the score
  0x...+4 (+4) was 1 -> ok
```

The game immediately shows **YOU WIN** with the current (possibly tiny) score.

`setoff <offset> <value>` writes relative to the single found candidate, so the
attacker never has to copy a raw hex address. `peek`/`poke` do the same with
explicit addresses.

**Verified:** against `test_target.exe`, whose heap struct mirrors the game
(`score` then `state`, like `score` then `gamestate`). `hunt 1337` found the score,
`setoff 4 2` wrote the neighbor, and the target reported `WON via poke! state = 2`.

### Evidence: real game, 2026-12-15

After `hunt` found the score, `peek` showed the neighbor 4 bytes later holding
`1` (PLAYING) — exactly as predicted from the source layout:

![peek shows gamestate=1 at score+4](img/rt02-peek-neighbor.png)

`setoff 4 2` wrote `2` (WON). The game jumped straight to the win screen with
**score 50** and most fish still on screen — the win was never earned:

![YOU WIN with score 50 and fish still on screen](img/rt02-you-win.webp)

*(Finding while reproducing: poking the state while the game was paused made the
PAUSED and WON overlays draw on top of each other. That was a drawing bug in the
pause feature — the overlay now only draws during active play.)*

## 4. Impact

- A round can be "won" instantly with any score, including 0.
- Combined with RT-01, an attacker submits a forged high score *and* a win in one go.
- Any future "games won" or "win streak" leaderboard is meaningless.

## 5. Recommended fixes (Blue Team)

| Fix | Stops | Phase |
|---|---|---|
| `ProtectedValue<int>` for `gamestate` (masked + checksum) | Value scanning, blind writes | 2 |
| State-transition guard: only `update()` may set `WON`, and only when all fish are caught; a mismatch between `gamestate` and the caught-fish count is flagged | Direct writes to the state | 2 |
| Keep `gamestate` away from `score` in memory / behind indirection | The "+4 neighbor" shortcut | 2 |
| Server-side: a win is accepted only if the replayed inputs actually catch all 10 fish | Everything client-side | 4 |
