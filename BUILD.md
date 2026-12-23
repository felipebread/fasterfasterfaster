# Building from source

Use PowerShell 7 on Windows and [Zig 0.14.1](https://ziglang.org/download/). Put Zig on PATH or pass the full compiler path with `-Compiler`. Run the commands from this directory. Build outputs and compiler caches stay under `build`. There is no installation step in the build.

```powershell
.\build.ps1 test
.\build.ps1 release
```

The plugin to install is `build\release\FasterFasterFaster.asi`. The production code is in `src\wall.c` and `src\frame_options.h`. The test executable runs simulated Win32 and XInput calls against those same handlers. The supplied INI belongs in the game folder.
