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

## Arch Linux package

Builds and installs a pacman package from this checkout:

```bash
cd packaging/arch && makepkg -si
```

## Windows download

Tagged versions are built by GitHub Actions and published on the repository's
**Releases** page as a portable zip and an installer. See
[packaging/windows/README.md](packaging/windows/README.md#release-from-github)
for how to publish one.

## Build on Windows

Result: `dist\EntroTransfer\EntroTransfer.exe` with all DLLs (portable folder),
plus `dist\EntroTransfer-<version>-Setup.exe` when Inno Setup is installed.
Needs Windows 10 (1809) or later, 64-bit.

> This procedure has not been run on Windows yet. If a step fails, the full
> guide with alternatives is in [packaging/windows/README.md](packaging/windows/README.md).

### 1. Install the tools

1. **Git for Windows**: <https://git-scm.com/download/win>
2. **Qt** with the Qt Online Installer: <https://www.qt.io/download-qt-installer>.
   Sign in with a free Qt account, choose *Custom installation* and select:
   - under **Qt → Qt 6.x** (6.6 or newer): `MinGW 64-bit`
   - under **Build Tools**: the matching `MinGW ... 64-bit`, `CMake` and `Ninja`

   Keep the default folder `C:\Qt`.
3. Optional, for the installer: **Inno Setup 6** from <https://jrsoftware.org/isinfo.php>.
   Add its folder (`C:\Program Files (x86)\Inno Setup 6`) to `PATH`.

### 2. Get the source

```powershell
git clone https://github.com/dev-sajid007/entro-transfer.git
cd entro-transfer
```

### 3. Find your Qt folders

The folder names contain version numbers, so check what was installed:

```powershell
dir C:\Qt
dir C:\Qt\Tools
```

You need two paths:

- the Qt kit, for example `C:\Qt\6.8.0\mingw_64`
- the MinGW compiler, for example `C:\Qt\Tools\mingw1310_64\bin`

### 4. Put the compiler, CMake and Ninja on PATH

In the same PowerShell window (replace the MinGW folder with yours):

```powershell
$env:PATH = "C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;$env:PATH"
```

Check that all three are found:

```powershell
g++ --version; cmake --version; ninja --version
```

### 5. Build

```powershell
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
.\packaging\windows\build.ps1 -QtDir C:\Qt\6.8.0\mingw_64
```

The script configures and compiles a Release build, copies the executable to
`dist\EntroTransfer\`, runs `windeployqt` to add the Qt DLLs and plugins, and
runs Inno Setup if `iscc.exe` is on `PATH`.

### 6. Run

```powershell
.\dist\EntroTransfer\EntroTransfer.exe
```

To use it on another PC, copy the whole `dist\EntroTransfer` folder or run the
Setup program.

### 7. Install rsync for uploads

The app uploads by running `rsync` over `ssh`. Windows has `ssh` but not `rsync`.

1. Install MSYS2 from <https://www.msys2.org>.
2. In the *MSYS2* shell run `pacman -S rsync openssh`.
3. Add `C:\msys64\usr\bin` to the user `PATH` (Settings → System → About →
   Advanced system settings → Environment Variables) and restart EntroTransfer.

Without rsync the app starts, but every upload fails with
"rsync isn't installed or couldn't be started."

Uploads on Windows are untested. The app passes Windows paths (`C:\...`) to
rsync, and MSYS2's rsync expects `/c/...`, so uploads may fail until the app
converts paths.

### Troubleshooting

| Problem | Fix |
| --- | --- |
| `cmake` / `ninja` / `g++` is not recognized | Step 4 was skipped or the folder names differ. Check with `dir C:\Qt\Tools` |
| `Could not find a package configuration file provided by "Qt6"` | The `-QtDir` path is wrong. It must contain `bin\windeployqt.exe` |
| `build.ps1 cannot be loaded because running scripts is disabled` | Run the `Set-ExecutionPolicy` line from step 5 first |
| Link errors mentioning `__imp_` or `std::` symbols | The compiler on `PATH` is not the MinGW that belongs to the Qt kit. Use the one from `C:\Qt\Tools` |
| The app does not start on another PC ("Qt6Core.dll was not found") | Copy the whole `dist\EntroTransfer` folder, not only the `.exe` |
| "Inno Setup (iscc.exe) not found" | Only the installer was skipped; the portable folder is complete |

Using Visual Studio instead of MinGW: install the `MSVC 2022 64-bit` Qt kit,
open *Developer PowerShell for VS 2022* and pass `-QtDir C:\Qt\6.8.0\msvc2022_64`.
Step 4 is then not needed for the compiler.

## Notes

- Authentication is key-based. The app runs `ssh` in batch mode, so it never
  prompts for a password; a host must already be in `known_hosts`.
- Design system, tokens and theming: [docs/DESIGN_SYSTEM.md](docs/DESIGN_SYSTEM.md).
- Status and next steps: [PROGRESS.md](PROGRESS.md).
