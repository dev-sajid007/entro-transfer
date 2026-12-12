# Building EntroTransfer for Windows

There are three ways to get a Windows build:

| Method | Where it runs | Result |
| --- | --- | --- |
| [Release from GitHub](#release-from-github) | GitHub Actions | Portable zip and installer on the Releases page |
| [A. Native build](#a-native-build-on-windows) | A Windows 10/11 PC | Portable folder, and an installer if Inno Setup is installed |
| [B. Cross-compile](#b-cross-compile-from-arch-linux) | Arch Linux | Portable `.zip` (does not link yet) |

> **Status (2026-12-12):** no working Windows build exists yet.
>
> - Method A has not been run.
> - Method B was run on Arch with mingw-w64 GCC 16.2 and Qt 6.12.1: every source
>   file compiles, but the final link fails (see the limits under method B).

The result is a 64-bit application. It needs Windows 10 (1809) or later, which
is what Qt 6 supports.

---

## Release from GitHub

`.github/workflows/release.yml` builds on a GitHub-hosted Windows machine with
Qt's MinGW kit, bundles the DLLs and builds the installer.

**Try a build without releasing:** on GitHub open *Actions → Windows release →
Run workflow*. When it finishes, download the files from the run's *Artifacts*.

**Publish a release:** make sure the version in `CMakeLists.txt`
(`project(EntroTransfer VERSION x.y.z ...)`) is the one you want, then push a
matching tag:

```bash
git tag v0.1.0
git push origin v0.1.0
```

The workflow creates the release `v0.1.0` and attaches
`EntroTransfer-0.1.0-windows-x64.zip` and `EntroTransfer-0.1.0-Setup.exe`.
It fails early if the tag and the CMake version differ. To change the version,
also update `AppVersion` in `installer.iss` and the numbers in `entrotransfer.rc`.

Notes:

- The executable is not code-signed, so Windows SmartScreen shows an
  "unknown publisher" warning on first run.
- Pushing changes to the workflow file needs a token with the `workflow` scope.

---

## A. Native build on Windows

### 1. Install the tools

1. **Qt 6.6 or newer** with the Qt Online Installer from <https://www.qt.io/download-qt-installer>.
   In the component list select one kit:
   - `MinGW 64-bit` (simplest: the installer also offers the matching MinGW
     compiler under *Build Tools*; select that too), or
   - `MSVC 2022 64-bit` (needs Visual Studio 2022 or the Build Tools with the
     "Desktop development with C++" workload).

   Qt SVG is part of the base selection. No other add-on modules are needed.
2. **CMake** and **Ninja**. Both are offered under *Build Tools* in the Qt
   installer, or install them with `winget install Kitware.CMake Ninja-build.Ninja`.
3. Optional, for the installer: **Inno Setup 6** from <https://jrsoftware.org/isinfo.php>,
   with `iscc.exe` on `PATH`.

### 2. Open a shell with the compiler on PATH

- **MinGW kit:** open PowerShell and add the Qt-provided tools, adjusting the
  versions to what you installed:

  ```powershell
  $env:PATH = "C:\Qt\Tools\mingw1510_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\Ninja;$env:PATH"
  ```

- **MSVC kit:** open *Developer PowerShell for VS 2022* (x64).

### 3. Build

From the repository root, pass the folder of the kit you installed:

```powershell
.\packaging\windows\build.ps1 -QtDir C:\Qt\6.8.0\mingw_64
```

If PowerShell refuses to run the script, allow it for this session first:

```powershell
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
```

The script:

1. configures and builds a Release build in `build-windows\`,
2. copies `EntroTransfer.exe` to `dist\EntroTransfer\`,
3. runs `windeployqt` to copy the Qt DLLs and plugins next to it,
4. runs Inno Setup, if found, and writes
   `dist\EntroTransfer-<version>-Setup.exe`.

`dist\EntroTransfer\` is portable: copy the whole folder to another PC and run
`EntroTransfer.exe`.

### Building by hand

```powershell
cmake -S . -B build-windows -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:\Qt\6.8.0\mingw_64
cmake --build build-windows
C:\Qt\6.8.0\mingw_64\bin\windeployqt.exe --release build-windows\entrotransfer.exe
```

To run the unit tests, leave out `-DENTROTRANSFER_BUILD_TESTS=OFF` (the script
sets it) and run `ctest --test-dir build-windows --output-on-failure`. Two tests
use a POSIX shell script as a stand-in for `rsync` and are expected to fail on
Windows.

---

## B. Cross-compile from Arch Linux

This builds the Windows executable on Linux with the mingw-w64 compiler.

### 1. Install the compiler and host tools

```bash
sudo pacman -S --needed mingw-w64-gcc qt6-base qt6-svg cmake ninja
```

The host `qt6-base` provides `moc`, `rcc` and `uic`. **Its version must be the
same as the Windows Qt you download in the next step.** Check it with
`pacman -Q qt6-base`.

### 2. Download Qt for Windows (MinGW build)

Download the `qtbase` and `qtsvg` archives for your version from
`https://download.qt.io/online/qtsdkrepository/windows_x86/desktop/`, in
`qt6_<version>/qt6_<version>_mingw/qt.qt6.<version>.win64_mingw/`, and unpack
both into `build-windows/qt`. For Qt 6.12.1:

```bash
B=https://download.qt.io/online/qtsdkrepository/windows_x86/desktop/qt6_6121/qt6_6121_mingw/qt.qt6.6121.win64_mingw
P=6.12.1-0-202611180427
S=-Windows-Windows_11_24H2-Mingw-Windows-Windows_11_24H2-X86_64.7z
mkdir -p build-windows/dl build-windows/qt
for m in qtbase qtsvg; do
    curl -fL -o build-windows/dl/$m.7z "$B/$P$m$S"
    echo "$(curl -fsL "$B/$P$m$S.sha1" | cut -c1-40)  build-windows/dl/$m.7z" | sha1sum -c -
    bsdtar -xf build-windows/dl/$m.7z -C build-windows/qt
done
```

Each archive is checked against the SHA-1 published next to it.

### 3. Build

```bash
./packaging/windows/cross-build.sh
```

This writes `dist/EntroTransfer-<version>-windows-x64.zip`. The script copies
the Qt DLLs, the plugins and the MinGW runtime next to the executable, and
stops with an error if any required DLL is missing from the bundle.

Use `WINDOWS_QT=/path/to/qt` or `HOST_QT=/path/to/host/qt` to override the
default locations.

Known problem, and limits of this method:

- **The link step currently fails** with
  `undefined reference to '__imp___argc'`. The official Qt MinGW binaries are
  built against the old `msvcrt` C runtime, while Arch's mingw-w64 targets the
  newer `ucrt`. The two cannot be mixed safely, so this is not just a missing
  flag. Ways forward: use method A, or cross-compile with the same toolchain Qt
  uses for its `llvm_mingw` kit (llvm-mingw, which targets `ucrt`) together with
  that Qt kit.
- No installer is produced, only the zip.
- The result cannot be run on Linux without Wine, so test it on a real Windows PC.

---

## Runtime requirements on Windows

EntroTransfer uploads by running `rsync` over `ssh`. Both must be on `PATH`:

- **ssh:** included in Windows 10 and 11 (*OpenSSH Client* optional feature).
- **rsync:** not included in Windows. Install it with MSYS2
  (`pacman -S rsync openssh` in the MSYS2 shell, then add `C:\msys64\usr\bin` to
  `PATH`) or cwRsync.

`rsync` from MSYS2 or cwRsync must use the `ssh` from the same package, not the
Windows one, so keep that package's folder ahead of `C:\Windows\System32\OpenSSH`
on `PATH`. Paths are passed to rsync as Windows paths (`C:\Users\...`); MSYS2
rsync expects `/c/Users/...`, so uploads on Windows may need a path conversion
that the app does not do yet.

Without `rsync`, the app starts and every upload fails with
"rsync isn't installed or couldn't be started."

Other notes:

- Login is key-based only. There is no password prompt.
- The server must already be in `known_hosts`. Connect once from a terminal
  (`ssh user@host`) and accept the host key first.
- Server profiles are stored in `%USERPROFILE%\.config\entro-transfer\servers.json`.

---

## Files in this folder

| File | Purpose |
| --- | --- |
| `build.ps1` | Native Windows build, deployment and installer |
| `installer.iss` | Inno Setup script |
| `entrotransfer.rc` | Executable icon and version information |
| `cross-build.sh` | Cross-compile from Linux and create the zip |
| `mingw-toolchain.cmake` | CMake toolchain file used by `cross-build.sh` |
| `system-dlls.txt` | DLLs that are part of Windows, used by the bundle check |
