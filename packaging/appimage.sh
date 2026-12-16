#!/bin/sh
# Aufruf im Projektordner.
# Voraussetzungen: cmake, ninja, linuxdeploy, linuxdeploy-plugin-qt und optional ffprobe im PATH.
# Setze BUNDLE_FFPROBE=0, um das System-ffprobe nicht mit einzupacken (erfordert dann ffprobe auf dem Zielsystem).
# Setze BUNDLE_YTDLP=1, um das im PATH gefundene yt-dlp nach usr/bin/yt-dlp einzupacken
# (wird direkt kopiert, da das offizielle yt-dlp ein Python-Zipimport-Skript und kein ELF-Binary ist).
# Für Video-Thumbnails ohne yt-dlp-Sidecar und 1080p+-Merges nutzt Filmspind optional ffmpeg aus dem Zielsystem-PATH.
# Für maximale Distro-Kompatibilität auf einer möglichst alten glibc-Basis (z. B. Ubuntu 22.04) bauen.
set -eu

if [ ! -f CMakeLists.txt ]; then
    echo "Fehler: Bitte direkt im Projektordner (mit CMakeLists.txt) ausführen." >&2
    exit 1
fi

for tool in cmake ninja linuxdeploy linuxdeploy-plugin-qt; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "Fehler: '$tool' wurde nicht im PATH gefunden." >&2
        exit 1
    fi
done

APP_ID="io.github.filmspind.Filmspind"
BUILD_DIR="build-appimage"
APP_DIR="$PWD/AppDir"
BUNDLE_FFPROBE="${BUNDLE_FFPROBE:-1}"
BUNDLE_YTDLP="${BUNDLE_YTDLP:-0}"
CLEAN_BUILD="${CLEAN_BUILD:-1}"

cleanup() {
    if [ "$CLEAN_BUILD" = "1" ]; then
        rm -rf "$BUILD_DIR" "$APP_DIR"
    fi
}
trap cleanup EXIT

rm -rf "$BUILD_DIR" "$APP_DIR"
cmake -S . -B "$BUILD_DIR" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr -DBUILD_TESTING=OFF
cmake --build "$BUILD_DIR"
DESTDIR="$APP_DIR" cmake --install "$BUILD_DIR"

set -- \
    --appdir "$APP_DIR" \
    --plugin qt \
    --executable "$APP_DIR/usr/bin/filmspind" \
    --desktop-file "$APP_DIR/usr/share/applications/${APP_ID}.desktop" \
    --icon-file "packaging/${APP_ID}.png" \
    --output appimage

if [ "$BUNDLE_FFPROBE" = "1" ]; then
    if ! FFPROBE_BIN="$(command -v ffprobe)"; then
        echo "Fehler: 'ffprobe' nicht gefunden (oder BUNDLE_FFPROBE=0 setzen)." >&2
        exit 1
    fi
    set -- --executable "$FFPROBE_BIN" "$@"
fi

if [ "$BUNDLE_YTDLP" = "1" ]; then
    if ! YTDLP_BIN="$(command -v yt-dlp)"; then
        echo "Fehler: 'yt-dlp' nicht gefunden (oder BUNDLE_YTDLP=0 setzen)." >&2
        exit 1
    fi
    IS_STANDALONE=0
    MAGIC="$(head -c 4 "$YTDLP_BIN" | od -An -tx1 | tr -d ' \n')"
    if [ "$MAGIC" = "7f454c46" ]; then
        IS_STANDALONE=1
    elif command -v python3 >/dev/null 2>&1 &&
        python3 -c 'import sys, zipfile; sys.exit(0 if zipfile.is_zipfile(sys.argv[1]) else 1)' "$YTDLP_BIN"; then
        IS_STANDALONE=1
    fi
    if [ "$IS_STANDALONE" != "1" ]; then
        echo "Fehler: '$YTDLP_BIN' ist kein eigenständiges yt-dlp-Zipapp- oder ELF-Binary (vermutlich ein Distro-Wrapper-Skript)." >&2
        echo "Bitte das offizielle yt-dlp-Release-Binary verwenden (oder BUNDLE_YTDLP=0 setzen)." >&2
        exit 1
    fi
    install -Dm755 "$YTDLP_BIN" "$APP_DIR/usr/bin/yt-dlp"
fi

QML_SOURCES_PATHS=qml EXTRA_QT_PLUGINS="${EXTRA_QT_PLUGINS:-svg;imageformats;tls}" linuxdeploy "$@"
