# C++ Chess Board

A plain visual chess board built with C++17 and SFML. It starts from the standard
position and supports clicking and dragging pieces with basic move validation.

## Build with Visual Studio or a command prompt

Requirements:

- CMake 3.16 or newer
- A C++17 compiler
- Internet access on the first build (CMake downloads SFML)

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\chess_board.exe
```
