# RT-01 — Score manipulation via external memory editing

| | |
|---|---|
| **ID** | RT-01 |
| **Target** | `gCanvas::score` (`src/gCanvas.h`) |
| **Severity** | High: any leaderboard score can be forged |
| **Attacker skill** | Very low (free tools, about 2 minutes) |
| **Tools** | Cheat Engine, `cheats/score_trainer` |
| **Status** | ✅ Reproduced on 2026-12-14 (real game). Open: to be fixed by the `ProtectedValue<T>` defense |

## 1. Summary

The score is stored as a plain 32-bit `int` inside the heap-allocated `gCanvas`
object. Its values are predictable (0 → 10 → 20 …), and the game prints the exact
value to the console (`Fish caught! Score: 20`). An attacker can locate it with
two value scans and overwrite it from another process. The game does no
integrity checking, so the forged value is shown and accepted.

## 2. Root cause

1. **Plaintext storage.** The in-memory value equals the displayed value.
2. **Predictable changes.** +10 per fish and −5/−2 per hazard make filtering trivial.
3. **Information leak.** `gLogi("CatAndFish") << "Fish caught! Score: " << score;`
   tells the attacker the exact value to search for.
4. **No integrity check.** Nothing notices that `score` changed without a
   matching game event.
5. **Process is fully open.** Any same-user process can `OpenProcess` the game
   with `PROCESS_VM_WRITE`.

## 3. Reproduction A: Cheat Engine (manual)

> Cheat Engine is a free, widely used memory scanner. Download it **only from
> its official website** and decline the bundled offers in the installer.

1. Start the game (`.\run.ps1`), press **Enter**, and catch one fish (score **10**).
2. In Cheat Engine, open the process list and pick **GlistApp.exe**.
3. Value type: **4 Bytes**, Scan type: **Exact Value**. Enter `10`, then **First Scan**.
   *(Thousands of results.)*
4. Catch another fish (score **20**). Enter `20`, then **Next Scan**.
5. Repeat until 1–2 addresses remain. Double-click to add the address to the list.
6. Change the value to `9999`. The HUD shows **SCORE: 9999** on the next frame.
7. Optional: tick **Active** to freeze it. Bombs no longer reduce the score.

📸 *Cheat Engine evidence: to be added (`docs/red-team/img/rt01-ce-*.png`).*

## 4. Reproduction B: our own trainer (`cheats/score_trainer`)

The same attack, written from scratch, to show what Cheat Engine does internally:

```
OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | ...)
for each region from VirtualQueryEx:
    if MEM_COMMIT && MEM_PRIVATE && PAGE_READWRITE:   // the heap
        ReadProcessMemory(region) → find ints == value
WriteProcessMemory(address, 9999)
```

```text
.\cheats\score_trainer\build.ps1
.\cheats\score_trainer\score_trainer.exe        # with the game running

> hunt 10          # score on screen; then just keep playing
  candidates: 214 | changed like a score 2+ times: 0
  ...
FOUND the score at 0x... (current value 30).
> set 9999
> freeze 9999 30   # bombs can't reduce it for 30 s
```

`hunt` is a **behavioral scan**. The game never pauses, so the classic
"change the value, stop, type `next`" loop is hard to time. Instead, the trainer
polls every candidate about every 15 ms and drops any address that changes in a
way a score cannot (+1 frame counters, float bits, ...). The real score is the one
address that changes by +10, −5 or −2 at least twice. The classic
`scan` / `next <value>` commands are still available.

**Tip:** do **not** scan for `0` in the menu. Zero is everywhere: a test scan
matched about 53 million addresses in about 400 MB of heap.

### Evidence: real game, 2026-12-14

`hunt 41` scanned 271 MB of heap and got 375 candidates. While the game kept running,
every address that changed like something other than a score was dropped. The score
was found after two real score changes (41 → 46), and `set 9999` wrote the new value:

![Trainer: hunt → FOUND → set 9999](img/rt01-trainer-hunt.png)

The game shows the forged value on the next frame (paused here to take the screenshot):

![In-game HUD showing SCORE: 9999](img/rt01-score-9999.webp)

The legitimate maximum is 100 (10 fish × 10 points), so 9999 is impossible
without cheating. This is the first rule the server-side check will enforce.

### Tool tests

**Verified:** against `test_target.exe`, `scan 1337` → `next 4242` found
exactly one address and `set 9999` changed it. In a second version of the
target, the score goes up by +10 each second next to two decoy ints: one is a
+1 counter, the other never changes. `hunt 1337` found the score after two
changes, and `set 9999` took effect: the target's next +10 printed 10009. Attaching to and scanning the real game also works
(75 regions, about 408 MB).

## 5. Exercise: what is next to the score?

In `gCanvas.h`, `int score;` is followed by `static const` members, which take
no memory, and then by `int gamestate;`. After you have found the score address:

```
> peek <score_address> 4
```

One of the neighbors should be `1` (GAME_PLAYING). What happens if you
`poke` it to `2` (GAME_WON)? This is **RT-02** (see RT-02-instant-win.md).

## 6. Impact

- Any score can be submitted to a future leaderboard.
- "Invincibility" by freezing the score.
- Builds the foundation for RT-02 (instant win via `gamestate`).

## 7. Recommended fixes (Blue Team)

| Fix | Stops | Phase |
|---|---|---|
| `ProtectedValue<int>`: XOR-masked value with a rotating key and checksum | Value scanning, blind writes | 2 |
| Remove score values from release logs | Information leak | 2 |
| Event-sourced score: recompute from caught-fish and hazard-hit counters and compare | Any direct write | 2 |
| Handle access monitoring: detect processes holding `PROCESS_VM_WRITE` handles to the game | External trainers | 2 |
| Server-side check: score ≤ 100 and seed + input replay | Everything client-side | 4 |
