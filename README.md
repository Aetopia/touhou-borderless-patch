# Touhou Borderless Patch

> [!CAUTION]
> - Untested against [WINE](https://www.winehq.org).
> - Compatible with [thcrap](https://github.com/thpatch/thcrap).

Adds resizable window & borderless fullscreen support to Touhou games.

## Games
> [!TIP]
> This patch might work with other entires!
> - This list shows games that are confirmed to work.
> - Feel free to test it with other games & report back!

|Entry|Name|
|:-|:-|
|6|Embodiment of Scarlet Devil|
|9|Phantasmagoria of Flower View|
|9.5|Shoot the Bullet|
|10|Mountain of Faith|
|12|Undefined Fantastic Object|
|15|Legacy of Lunatic Kingdom|
|18|Unconnected Marketeers|
|19|Unfinished Dream of All Living Ghost|
|20|Fossilized Wonders|

> [!CAUTION]
> For games prior to Touhou 10, please install [d3d8to9](https://github.com/crosire/d3d8to9/releases/latest).
> - This will improve compatibility on modern systems.
> - This will allow the patch to function with these games.

### Showcase
https://github.com/user-attachments/assets/9d57d8a5-3f28-4521-9ebc-fdd175e5f498

### Tweaks
> [!IMPORTANT]
> The games are now [DPI aware](https://learn.microsoft.com/windows/win32/hidpi/high-dpi-desktop-application-development-on-windows#dpi-awareness-mode) to avoid bitmap stretching.

#### For all Touhou games:

- The presentation rate is constrained to 60 Hz.
- DirectInput no longer [blocks](https://learn.microsoft.com/previous-versions/windows/desktop/ee417921(v=vs.85)) the Windows key.

#### For Touhou 18 & later:

- The queried display resolution is spoofed.
- The inbox borderless windowed is overridden.

## Usage

> [!IMPORTANT]
> The patch will promote screen modes as follows:
> |Game|→|Patch|
> |:-:|:-:|:-:|
> |Windowed|→|Resizable Window|
> |Fullscreen|→|Borderless Fullscreen|
>
> Use the highest available resolution when playing.

- [Download](https://github.com/Aetopia/touhou-borderless-patch/releases/latest) the latest release of the patch.
- Locate a supported game on your system.
- Place `dinput8.dll` in the game's install folder.

## Build
- Install [MinGW](https://www.mingw-w64.org) (x86 + UCRT).
- Run [`BUILD.cmd`](BUILD.cmd) to build.