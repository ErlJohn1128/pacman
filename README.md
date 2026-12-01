# Pacman (CMake)

This is a CMake-based copy of the Pacman project. The original Visual Studio
project remains unchanged in `Coding_Projects/Games/Pacman`.

## Requirements

- Visual Studio 2026 with the C++ desktop development workload
- CMake 3.25 or newer
- SFML 3.1 installed at `C:\SFML-3.1.0`

If SFML is installed elsewhere, change `CMAKE_PREFIX_PATH` in
`CMakePresets.json` to the SFML installation directory.

## Build and run

Open this folder in VS Code, then run these commands in its terminal:

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
.\build\Debug\Pacman.exe
```

The post-build step places the game assets and SFML runtime DLLs beside the
executable. In VS Code, the CMake Tools extension can also select the
`Windows x64 (Visual Studio 2026)` configure preset and use its Configure,
Build, and Debug actions.

## How to play

- Press Enter to start; move with WASD or the arrow keys.
- Collect dots for points and clear the maze to win.
- Power pellets let Pacman eat ghosts for a short time.
- Avoid ghosts when they are not frightened. You have three lives.
- Press Escape to pause or resume. After winning or losing, press Enter to play
  again.
