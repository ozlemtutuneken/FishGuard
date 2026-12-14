# 🛡️ FishGuard

**Red team + blue team game security research on my own C++ game.**

I built [Cat & Fish](https://github.com/ozlemtutuneken/Cat-And-Fish), a 2D arcade
game in C++ on GlistEngine. In FishGuard I **attack it like a cheater would**: I write
my own cheat tools, document every attack in a pentest-style report, and then
**build a layered anti-cheat** and measure which defense stops which attack.

> ⚠️ **Educational project.** Every attack here targets my own game only.
> The cheat tools are not for use against software you do not own or against
> online games.

---

## 🎯 Latest result: RT-01, score forged to 9999

My own external memory scanner (no Cheat Engine) attached to the running game,
found the score in about 271 MB of heap with a **behavioral scan**, and overwrote it:

| Trainer | Game |
|---|---|
| ![trainer](docs/red-team/img/rt01-trainer-hunt.png) | ![score 9999](docs/red-team/img/rt01-score-9999.webp) |

The highest legitimate score is **100**, so 9999 is impossible without cheating.
→ Full report: [RT-01: Score manipulation via external memory editing](docs/red-team/RT-01-score-memory-edit.md)

---

## 🗺️ Roadmap

```
✅ Phase 0  Groundwork: hitbox/jump bug fixes, deterministic seeded RNG, pause
🔴 Phase 1  Red team: write the cheats, document each one
   ✅ RT-01  Score memory edit (external trainer, behavioral scan)
   ⬜ RT-02  Instant win (gamestate / fish flags)
   ⬜ RT-03  Speed hack (frame-based physics + time hooking)
   ⬜ RT-04  God mode (assembly patch of the hazard penalty)
   ⬜ RT-05  DLL injection
🔵 Phase 2  Memory & process protection (ProtectedValue<T>, integrity checks,
            debugger / module / hook detection)
🔵 Phase 3  Online leaderboard with HMAC-signed, replay-protected submissions
🔵 Phase 4  Server-side validation: deterministic replay (seed + inputs)
            + ML anomaly detection
📊 Phase 5  Detection matrix (attack × defense) and performance cost
```

## 🧱 Planned architecture

```
┌──────────────────────────────────────────┐
│  4. Server validation + ML anomaly       │  ← is this score even possible?
├──────────────────────────────────────────┤
│  3. Network: signed, replay-safe packets │  ← packet tampering, replays
├──────────────────────────────────────────┤
│  2. Process: debugger / DLL / hooks      │  ← injection, debugging
├──────────────────────────────────────────┤
│  1. Memory integrity (in-game)           │  ← trainers, Cheat Engine
└──────────────────────────────────────────┘
```

**Why the seeded RNG matters.** All gameplay randomness goes through
`gGameRng` (xorshift64*), seeded once per round. The same seed and the same inputs
always produce the same round, so the server can later **re-simulate a submitted
game and check its score** instead of trusting the client.

## 📁 Repository layout

```text
FishGuard/
├── src/                  The game (Cat & Fish), plus gGameRng.h
├── cheats/               🔴 Red team tools (educational)
│   └── score_trainer/    External memory scanner/writer (RT-01)
├── docs/
│   └── red-team/         Pentest-style finding reports + evidence
├── assets/               Sprites, sounds, fonts
├── run.ps1               Build/run helper
└── CMakeLists.txt
```

## ▶️ Build & run (Windows)

Requires [GlistEngine](https://github.com/GlistEngine/GlistEngine) with this repo
placed in `glist/myglistapps/`.

```powershell
.\run.ps1 -Build                          # build the game and run it
.\cheats\score_trainer\build.ps1          # build the RT-01 trainer
```

## 🎮 The game

Catch fish (+10), avoid bombs (−5) and fishbones (−2). Catch all 10 fish to win.

| Key | Action |
|---|---|
| A / D | Move |
| W | Jump |
| S | Fall faster |
| P | Pause |
| H | Developer mode (FPS, state, seed, hitboxes) |
| Enter / R | Start / restart |

![Gameplay](screenshots/gameplay.png)

## 🛠️ Tech

C++ · GlistEngine (OpenGL) · Win32 API (`VirtualQueryEx`, `ReadProcessMemory`,
`WriteProcessMemory`) · CMake · Clang

---

*Author: Özlem Tütüneken, Software Engineering student (İstanbul Aydın University).*
