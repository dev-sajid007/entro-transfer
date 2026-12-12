#!/usr/bin/env bash
# Cross-compiles EntroTransfer for 64-bit Windows on Linux and produces
# dist/EntroTransfer-<version>-windows-x64.zip (portable: unzip and run).
#
# Needs:
#   - mingw-w64 GCC            (Arch: sudo pacman -S mingw-w64-gcc)
#   - a host Qt 6 of the SAME version as the Windows Qt (its moc/rcc/uic are used)
#   - Qt for Windows, MinGW build, unpacked into $WINDOWS_QT
#     (qtbase and qtsvg archives from download.qt.io, .../qt6_<ver>_mingw/)
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
WINDOWS_QT="${WINDOWS_QT:-$ROOT/build-windows/qt}"
HOST_QT="${HOST_QT:-/usr}"
BUILD="$ROOT/build-windows/build"
VERSION="$(sed -n 's/^project(EntroTransfer VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")"
DIST="$ROOT/dist/EntroTransfer"
ZIP="$ROOT/dist/EntroTransfer-$VERSION-windows-x64.zip"
MINGW_BIN="$(dirname "$(x86_64-w64-mingw32-g++ -print-file-name=libstdc++-6.dll)")"

[ -f "$WINDOWS_QT/lib/cmake/Qt6/Qt6Config.cmake" ] || { echo "Qt for Windows not found in $WINDOWS_QT" >&2; exit 1; }

cmake -S "$ROOT" -B "$BUILD" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE="$ROOT/packaging/windows/mingw-toolchain.cmake" \
    -DENTRO_WINDOWS_QT="$WINDOWS_QT" \
    -DCMAKE_PREFIX_PATH="$WINDOWS_QT" \
    -DQT_HOST_PATH="$HOST_QT" \
    -DENTROTRANSFER_BUILD_TESTS=OFF
cmake --build "$BUILD"

rm -rf "$DIST" "$ZIP"
mkdir -p "$DIST/platforms" "$DIST/imageformats" "$DIST/iconengines" "$DIST/styles"
cp "$BUILD/entrotransfer.exe" "$DIST/EntroTransfer.exe"
x86_64-w64-mingw32-strip "$DIST/EntroTransfer.exe"

# Qt libraries and plugins (what windeployqt would copy).
for lib in Qt6Core Qt6Gui Qt6Widgets Qt6Svg; do
    cp "$WINDOWS_QT/bin/$lib.dll" "$DIST/"
done
cp "$WINDOWS_QT/plugins/platforms/qwindows.dll" "$DIST/platforms/"
cp "$WINDOWS_QT/plugins/imageformats/"{qsvg,qico}.dll "$DIST/imageformats/"
cp "$WINDOWS_QT/plugins/iconengines/qsvgicon.dll" "$DIST/iconengines/"
cp "$WINDOWS_QT/plugins/styles/"*.dll "$DIST/styles/" 2>/dev/null || true

# Compiler runtime.
for dll in libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll; do
    cp "$MINGW_BIN/$dll" "$DIST/" 2>/dev/null || cp "/usr/x86_64-w64-mingw32/bin/$dll" "$DIST/"
done

# Fail if the executable or a Qt DLL needs a DLL that is neither bundled nor part of Windows.
missing=0
for binary in "$DIST"/*.exe "$DIST"/*.dll "$DIST"/*/*.dll; do
    for dep in $(x86_64-w64-mingw32-objdump -p "$binary" | sed -n 's/^\s*DLL Name: //p'); do
        if ! find "$DIST" -iname "$dep" | grep -q . && ! grep -qix "$dep" "$ROOT/packaging/windows/system-dlls.txt"; then
            case "${dep,,}" in api-ms-win-*|ext-ms-win-*) continue ;; esac
            echo "MISSING: $(basename "$binary") needs $dep" >&2
            missing=1
        fi
    done
done
[ "$missing" -eq 0 ] || { echo "Bundle is incomplete." >&2; exit 1; }

(cd "$ROOT/dist" && bsdtar -a -cf "$ZIP" EntroTransfer)
echo "Wrote $ZIP"
