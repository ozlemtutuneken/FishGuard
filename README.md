# Cat & Fish

A 2D pixel-style arcade game developed in C++ using GlistEngine.

The player controls a cat, catches fish to earn points, and avoids bombs and fishbones while the difficulty gradually increases.

## Screenshots

### Gameplay

![Cat & Fish Gameplay](screenshots/gameplay.png)

### Main Menu

![Cat & Fish Main Menu](screenshots/menu.png)

### Developer Mode

![Cat & Fish Developer Mode](screenshots/debug-mode.png)

## Gameplay

- Catch a fish: **+10 points**
- Hit a bomb: **-5 points**
- Hit a fishbone: **-2 points**
- Catch all fish to win
- Hazards become more frequent as the game progresses

## Features

- Pixel-style 2D graphics
- Character movement and jumping
- Running animation
- Randomized fish spawning
- Dynamic fish movement
- Bomb and fishbone hazards
- Progressive difficulty system
- Collision detection
- Score system
- Floating score effects
- Particle effects when catching fish
- Sound effects
- Main menu
- Win screen
- Restart system
- Developer / debug mode
- Hitbox visualization
- FPS display

## Controls

| Key | Action |
|-----|--------|
| W | Jump |
| A | Move left |
| D | Move right |
| S | Fall faster |
| H | Toggle developer/debug mode |
| Enter | Start game |
| R | Restart after winning |

## Scoring

| Object | Score |
|--------|------:|
| Fish | +10 |
| Bomb | -5 |
| Fishbone | -2 |

## Technical Highlights

### Game State System

The game uses multiple states to control the overall game flow:

- Menu
- Playing
- Won

### Collision Detection

Custom collision detection is used for:

- Cat vs. fish
- Cat vs. bomb
- Cat vs. fishbone

Different hitbox sizes are used for different game objects.

### Hazard System

Bombs and fishbones:

- Spawn from random horizontal positions
- Launch upward from below the screen
- Fall back down using gravity
- Disappear after leaving the screen
- Respawn later from a different position
- Become more frequent as the player progresses

### Fish System

Fish have randomized:

- Positions
- Sizes
- Sprite variants
- Animation phases
- Directions

Fish can also reappear from different positions.

### Developer Mode

Press `H` during gameplay to enable developer mode.

Developer mode displays:

- FPS
- Current game state
- Score
- Player coordinates
- Collision hitboxes

This mode was created to make collision and gameplay debugging easier during development.

## Technologies

- C++
- GlistEngine
- OpenGL-based rendering
- CMake
- Eclipse CDT

## Project Structure

```text
Cat-And-Fish/
├── assets/
│   ├── fonts/
│   ├── images/
│   │   └── oyun/
│   │       ├── background/
│   │       ├── character/
│   │       └── hazards/
│   └── sounds/
│
├── src/
│   ├── gApp.cpp
│   ├── gApp.h
│   ├── gCanvas.cpp
│   ├── gCanvas.h
│   ├── gFish.cpp
│   ├── gFish.h
│   ├── gHazard.cpp
│   ├── gHazard.h
│   └── main.cpp
│
├── CMakeLists.txt
└── README.md
