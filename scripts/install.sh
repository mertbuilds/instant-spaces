#!/bin/bash
set -euo pipefail

REPO="$(cd "$(dirname "$0")/.." && pwd)"
LABEL="studio.vinena.instant-spaces"
DEST_DIR="${HOME:?}/Library/Application Support/InstantSpaces"
DEST_BIN="$DEST_DIR/instant-spaces"
PLIST_SRC="$REPO/launchd/$LABEL.plist"
PLIST_DEST="${HOME:?}/Library/LaunchAgents/$LABEL.plist"
DOMAIN="gui/$(id -u)"

make -C "$REPO" build sign
mkdir -p "$DEST_DIR" "${HOME:?}/Library/LaunchAgents"
cp "$REPO/build/instant-spaces" "$DEST_BIN.new"
mv -f "$DEST_BIN.new" "$DEST_BIN"
codesign --verify --strict -v "$DEST_BIN"
sed "s|__HOME__|${HOME:?}|g" "$PLIST_SRC" > "$PLIST_DEST"

if launchctl print "$DOMAIN/$LABEL" >/dev/null 2>&1; then
    launchctl kickstart -k "$DOMAIN/$LABEL"
    echo "restarted $LABEL"
else
    launchctl bootstrap "$DOMAIN" "$PLIST_DEST"
    echo "loaded $LABEL"
fi
echo "binary: $DEST_BIN"
echo "log: ${HOME:?}/Library/Logs/instant-spaces.log"
