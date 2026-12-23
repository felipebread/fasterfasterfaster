# FasterFasterFaster (0.1.1)

An ASI patch that removes a measured delay at the foreground frame wait in WALL-E. It can also reduce repeated checks of empty XInput slots. It leaves the renderer, assets, resolution, frame counter and physics code alone. High frame rates still break physics (thats the whole point of this duh)

## Build and install

Follow [BUILD.md](BUILD.md) to compile and test the x86 plugin with Zig 0.14.1 from source. it outputs to `build\release\FasterFasterFaster.asi`. If upgrading from the earlier name, remove the old ASI before installing this one. Copy any custom values into the new INI under `[FasterFasterFaster]`.

1. Close the game. Find the directory containing `WALL-E.exe`. The current supported executable is the latest steam release (353154f4a60bb72d443dce8d812058552c8fbc09c5d3ece610dcc7d37519eade)
2. Use an x86 loader that calls `InitializeASI`, such as ThirteenAG's loader (prefered) . Install the x86 asi loader beside the EXE, preferably as dinput8.dll. Keep any existing compatible loader.
3. Place `FasterFasterFaster.ini` and `FasterFasterFaster.asi` next to `WALL-E.exe`. Leave other game files alone.
4. Start through Steam as usual. If the directory is writable, check the timestamp on `FasterFasterFaster.log` next to the EXE. The default configuration should print the build check, `Frame wait ready` and `Original controller polling selected`. With the optional controller optimization enabled, look for `Empty controller check ready`. A conflict or a missing import disables the affected change. A stale or missing log cannot confirm activation. No reboot, elevated privileges or global timer changes are required by the plugin.

<details>
<summary>Optional DXVK 2.7.1 setup</summary>

DXVK translates Direct3D 9 to Vulkan. FasterFasterFaster works without it. You need a graphics driver with 32-bit Vulkan support, even on 64-bit Windows. [Windows support is unofficial](https://github.com/doitsujin/dxvk/wiki/Windows).

1. Close WALL-E. Check the folder containing `WALL-E.exe`. If another mod already uses `d3d9.dll` or `dxvk.conf`, skip these steps to avoid overwriting its files.
2. Download `dxvk-2.7.1.tar.gz` from the [official DXVK 2.7.1 release](https://github.com/doitsujin/dxvk/releases/tag/v2.7.1) and extract it.
3. WALL-E is a 32-bit game. Copy **only** `x32/d3d9.dll` from the extracted folder into the folder containing `WALL-E.exe`. Leave the ASI loader (`dinput8.dll`) in place.
4. To match the Intel benchmark setup, create a plain text file named `dxvk.conf` beside `WALL-E.exe` and add the line `d3d9.hideIntelGpu = False`. This keeps the Intel GPU visible to the game. You can skip this step on other GPUs.
5. Launch through Steam. Check for a freshly updated `WALL-E_d3d9.log` in the game folder and look for `DXVK: v2.7.1` near the top.

To return to native Direct3D 9, close WALL-E and remove the `d3d9.dll` you copied and the `dxvk.conf` you created. Leave FasterFasterFaster and its loader installed.

</details>

## Settings

Restart after editing the settings in the INI file. Keep the section name `[FasterFasterFaster]`.

| Entry | Default | Effect |
| --- | --- | --- |
| `Enabled` | 1 | Set to 1 to enable optimizations, 0 to turn them off. What did you expect this to do??? |
| `FrameYield` | 1 | Changes one 1 ms frame wait to a scheduler yield while the game owns the foreground window. Set to 0 for the original wait. |
| `EmptyPadRetryMs` | 0 | Keeps original polling. Try 100 to reduce CPU time spent on empty XInput slots. Already connected pads still receive every poll. A newly attached input device may take about the configured interval to appear, plus timer and frame granularity. Value from 0 to 1000 |

Version 0.1.1 makes the controller setting opt-in. limiting empty-slot polls helped CPU time but reduced fps in testing.

## Remove

Close WALL-E, remove `scripts/FasterFasterFaster.asi` and the INI and log created for it. Remove `dinput8.dll` only if you installed that copy and no other mod relies on it. Remove any optional graphics add-on independently following its own readme. Leave the original game files and other mods in place.

## Benchmarks

Benched on my laptop. i5 1135G7, Iris Xe, 16GB of DDR4. Running from AC power + highest performance profile

| Scene | Renderer | Original FPS | Patched FPS | 99th percentile ms, original → patched |
| --- | --- | ---: | ---: | ---: |
| Docking Bay | Native Direct3D 9 | 65.16 | 201.51 | 20.640 → 6.746 |
| Docking Bay | DXVK 2.7.1 | 66.60 | 355.59 | 19.604 → 4.349 |
| Lido-Deck Dash | DXVK 2.7.1 | 69.21 | 460.41 | 21.128 → 3.325 |
| Sandstorm Sprint | DXVK 2.7.1 | 183.51 | 316.16 | 8.466 → 4.797 |

Other DXVK versions were tested but 2.7.1 was the fastest. Mileage may very.

## Scope

The native binaries contain no renderer hooks or benchmark code. The benchmarks measured intervals between Direct3D 9 Present calls at 1280×720. Measurements depend on the scene, CPU, GPU, driver, timer resolution, background activity and external FPS limits. No physical gamepad was connected in the tests. The optional DXVK files are separate and unnecessary for the ASI to work.

## License

[Public domain](LICENSE)

DXVK and ASI loaders are available under their own licenses and are not shipped with the patch

### AI Disclaimer

<sup><sub>Reported Engagement with AI Level</sub></sup>

*REAL 4: AI models were an active collaborator in the making of this project,*
*generating a major portion of the core content, code and data processing.*
