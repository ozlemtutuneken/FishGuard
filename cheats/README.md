# cheats/ — Red Team tools

> **Educational use only.** Everything in this folder attacks **our own game**
> (Cat & Fish / FishGuard) so that the defenses in `anticheat/` can be built and
> measured against real attacks. Do not use these tools against software you do
> not own or online games: that breaks their terms of service and may be illegal.

| Tool | Attack | Report |
|---|---|---|
| `score_trainer/` | External memory scan + write (`ReadProcessMemory` / `WriteProcessMemory`) | [RT-01](../docs/red-team/RT-01-score-memory-edit.md) |
| `score_trainer/` | Instant win: write `gamestate` next to the score (`setoff`) | [RT-02](../docs/red-team/RT-02-instant-win.md) |
| `score_trainer/` | Speed hack: shrink the engine frame budget (`speed`) | [RT-03](../docs/red-team/RT-03-speed-hack.md) |
| `score_trainer/` | God mode: NOP the hazard-penalty code (`godmode`) | [RT-04](../docs/red-team/RT-04-god-mode.md) |

## Build

```powershell
.\cheats\score_trainer\build.ps1
```

Built `.exe` files are git-ignored.
