#!/usr/bin/env bash
# Builds a release package of the desktop app for one target.
#   ./package.sh <win-x64|linux-x64|osx-x64|osx-arm64> <version> [outDir]
# win-x64   -> portable single-file LogicAnalyzer.exe (zip, no installer)
# linux-x64 -> LogicAnalyzer-x86_64.AppImage (needs appimagetool on PATH)
# osx-*     -> LogicAnalyzer.app bundle (tar.gz, unsigned)
set -euo pipefail

RID=$1
VERSION=$2
OUT=$(mkdir -p "${3:-out}" && cd "${3:-out}" && pwd)
HERE=$(cd "$(dirname "$0")" && pwd)
PROJ="$HERE/../LogicAnalyzer/LogicAnalyzer.csproj"
WORK=$(mktemp -d)
PUB="$WORK/publish"

SINGLE=false
[ "$RID" = "win-x64" ] && SINGLE=true

dotnet publish "$PROJ" -c Release -r "$RID" --self-contained true -o "$PUB" \
  -p:PublishSingleFile=$SINGLE -p:IncludeNativeLibrariesForSelfExtract=$SINGLE \
  -p:DebugType=None -p:Version="$VERSION"

case "$RID" in
  win-x64)
    (cd "$PUB" && zip -qr "$OUT/LogicAnalyzer-$VERSION-win-x64-portable.zip" .)
    ;;
  linux-x64)
    APPDIR="$WORK/LogicAnalyzer.AppDir"
    mkdir -p "$APPDIR/usr/bin"
    cp -r "$PUB"/. "$APPDIR/usr/bin/"
    chmod +x "$APPDIR/usr/bin/LogicAnalyzer"
    cp "$HERE/../LogicAnalyzer/Assets/Logo.png" "$APPDIR/logicanalyzer.png"
    cat > "$APPDIR/logicanalyzer.desktop" <<DESK
[Desktop Entry]
Type=Application
Name=LogicAnalyzer
Exec=LogicAnalyzer
Icon=logicanalyzer
Categories=Development;Electronics;
DESK
    printf '#!/bin/sh\nHERE=$(dirname "$(readlink -f "$0")")\nexec "$HERE/usr/bin/LogicAnalyzer" "$@"\n' > "$APPDIR/AppRun"
    chmod +x "$APPDIR/AppRun"
    # --appimage-extract-and-run: CI containers have no FUSE
    ARCH=x86_64 appimagetool --appimage-extract-and-run "$APPDIR" "$OUT/LogicAnalyzer-$VERSION-x86_64.AppImage"
    ;;
  osx-x64|osx-arm64)
    APP="$WORK/LogicAnalyzer.app"
    mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
    cp -r "$PUB"/. "$APP/Contents/MacOS/"
    chmod +x "$APP/Contents/MacOS/LogicAnalyzer"
    cp "$HERE/../LogicAnalyzer/Assets/Logo.png" "$APP/Contents/Resources/"
    cat > "$APP/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>CFBundleName</key><string>LogicAnalyzer</string>
  <key>CFBundleDisplayName</key><string>LogicAnalyzer</string>
  <key>CFBundleIdentifier</key><string>de.tu-darmstadt.ies.logicanalyzer</string>
  <key>CFBundleVersion</key><string>$VERSION</string>
  <key>CFBundleShortVersionString</key><string>$VERSION</string>
  <key>CFBundleExecutable</key><string>LogicAnalyzer</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>NSHighResolutionCapable</key><true/>
  <key>LSMinimumSystemVersion</key><string>10.15</string>
</dict>
</plist>
PLIST
    tar -C "$WORK" -czf "$OUT/LogicAnalyzer-$VERSION-$RID.app.tar.gz" LogicAnalyzer.app
    ;;
  *)
    echo "Unknown target $RID" >&2; exit 1 ;;
esac

rm -rf "$WORK"
ls -lh "$OUT"
