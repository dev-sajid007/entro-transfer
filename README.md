# EntroTransfer

Secure file transfer to your servers over SSH. By Entrogic.

A native C++20 / Qt 6 Widgets desktop application. It manages saved server
profiles, browses local files and uploads them with `rsync` over `ssh`, with a
transfer queue and history. Server profiles are shared with the original
`entro-transfer.sh` script (`~/.config/entro-transfer/servers.json`).

## Build

Requirements: a C++20 compiler, CMake 3.21+, Qt 6.6+ (Widgets, Svg, Test).
At runtime: `rsync` and `ssh`.

Arch Linux:

```bash
sudo pacman -S --needed qt6-base qt6-svg cmake ninja rsync openssh
```

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build
```

```bash
ctest --test-dir build --output-on-failure
```

```bash
./build/entrotransfer
```

## Packages

**Arch Linux** (builds and installs a pacman package from this checkout):

```bash
cd packaging/arch && makepkg -si
```

**Windows** (portable folder in `dist\EntroTransfer`, plus an installer when Inno Setup 6 is installed). Run in a Developer PowerShell, with your Qt kit path:

```powershell
.\packaging\windows\build.ps1 -QtDir C:\Qt\6.8.0\msvc2022_64
```

On Windows the app needs `rsync.exe` and `ssh.exe` on `PATH` (for example from
MSYS2 or cwRsync; Windows ships OpenSSH but not rsync).

## Notes

- Authentication is key-based. The app runs `ssh` in batch mode, so it never
  prompts for a password; a host must already be in `known_hosts`.
- Design system, tokens and theming: [docs/DESIGN_SYSTEM.md](docs/DESIGN_SYSTEM.md).
- Status and next steps: [PROGRESS.md](PROGRESS.md).
