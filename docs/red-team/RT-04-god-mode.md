# RT-04 — God mode via code patching (NOP the hazard penalty)

| | |
|---|---|
| **ID** | RT-04 |
| **Target** | The `score -= 5` / `score -= 2` instructions in `gCanvas::checkHazardCollision()` |
| **Severity** | High: removes the only downside in the game; with RT-02 the game is fully controlled |
| **Attacker skill** | Medium (reading x86-64, patching code at runtime) |
| **Tools** | `cheats/score_trainer` (`godmode`); x64dbg for the manual method |
| **Status** | ✅ Reproduced 2026-12-15 (real game; bytes patched to NOP and restored). Open: to be fixed by Phase 2 code-integrity checks |

## 1. Summary

The previous attacks changed **data** (score, state, frame budget). This one changes
**code**. When a bomb or fishbone hits the cat, the game subtracts from the score.
By overwriting those subtract instructions with `NOP` (no-operation) bytes in the
running process, hazards stop reducing the score — classic **god mode**.

## 2. The instruction

Disassembly of `GlistApp.exe` (unoptimized build), inside
`gCanvas::checkHazardCollision()`:

```asm
; score -= 5  (bomb)
140004dde: 8b 81 80 34 00 00   mov  eax, [rcx+0x3480]   ; load score (member at +0x3480)
140004de4: 83 c0 fb            add  eax, -5             ; <-- the penalty
140004de7: 89 81 80 34 00 00   mov  [rcx+0x3480], eax   ; store score

; score -= 2  (fishbone)
140004f3e: 8b 81 80 34 00 00   mov  eax, [rcx+0x3480]
140004f44: 83 c0 fe            add  eax, -2             ; <-- the penalty
140004f47: 89 81 80 34 00 00   mov  [rcx+0x3480], eax
```

`add eax, -5` is the three bytes `83 C0 FB`; `add eax, -2` is `83 C0 FE`. Replacing
each with `90 90 90` (three `NOP`s) means the loaded score is stored back unchanged.
Both byte patterns occur **exactly once** in the whole binary.

## 3. Reproduction A — our trainer (`godmode`)

```text
> godmode
  bomb (-5): NOPed add instruction at 0x...4de4
  fishbone (-2): NOPed add instruction at 0x...4f44
  God mode ON: 2 penalty instruction(s) disabled.
> godmode off          # restore the original bytes
```

How it works:
1. Scan the process's **executable** memory regions (not the heap this time).
2. Find `83 C0 FB` / `83 C0 FE` wrapped by `mov eax,[rcx+disp]` and
   `mov [rcx+disp],eax` — i.e. exactly a `score -= imm`.
3. Code pages are read-only, so `VirtualProtectEx` temporarily makes the page
   writable, `WriteProcessMemory` writes `90 90 90`, protection is restored, and
   `FlushInstructionCache` clears the CPU's cached copy of the old code.

**Verified:** at the bomb site the 32-bit value read `0x89FBC083` (`83 c0 fb …`);
after `godmode` it read `0x89909090` (`90 90 90 …`) at both sites; after
`godmode off` it was `0x89FBC083` again. So the live code was patched and restored.

### Evidence: real game, 2026-12-15

`godmode` patched both penalty instructions in the running game:

![trainer god mode on](img/rt04-trainer-godmode.png)

With god mode on, the cat can sit in a cluster of bombs and the score stays put
(here **90**) — every bomb contact that would normally cost −5 does nothing:

![cat surrounded by bombs, score unchanged](img/rt04-bombs-no-damage.webp)

## 4. Reproduction B — x64dbg (manual, to read the assembly yourself)

> x64dbg is a free open-source debugger. Download it only from its official site.

1. Run the game, then in x64dbg: **File → Attach → GlistApp.exe**.
2. Right-click the CPU pane → **Search for → Current Module → Command**, enter
   `add eax, FFFFFFFB` (that is `add eax, -5`). Double-click the result to follow it.
3. You will land on `83 C0 FB` between a `mov eax,[rcx+...]` and `mov [rcx+...],eax`.
4. Right-click the line → **Binary → Fill with NOPs** (or **Assemble** → type `nop`).
5. Repeat for `add eax, FFFFFFFE` (the fishbone −2).
6. Resume. Bombs and fishbones no longer reduce the score.

This is the same edit the trainer does; doing it by hand shows the surrounding
load/store and how one instruction maps to three bytes.

## 5. Impact

- Removes the only risk in the game; combined with RT-01/RT-02 the result is total
  control of score and outcome.
- Demonstrates **runtime code modification**, the basis of trainers, "no-recoil"/
  "infinite ammo" cheats and many game hacks.

## 6. Recommended fixes (Blue Team)

| Fix | Stops | Phase |
|---|---|---|
| **Code integrity check**: hash the `.text` section (or just these sites) periodically and compare to a known-good hash | NOP patches, inline hooks | 2 |
| Prevent foreign writes: detect processes holding `PROCESS_VM_OPERATION`/`VM_WRITE` handles; watch for `VirtualProtect` on own code | External code patching | 2 |
| Don't trust the client's score at all; recompute server-side from the replay | Everything client-side | 4 |
| (Defense in depth) compute the penalty indirectly / in multiple places so one NOP is not enough | Single-site patch | 2 |
