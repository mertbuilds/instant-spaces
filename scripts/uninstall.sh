#!/bin/bash
set -euo pipefail

LABEL="studio.vinena.instant-spaces"
DEST_DIR="${HOME:?}/Library/Application Support/InstantSpaces"

launchctl bootout "gui/$(id -u)/$LABEL" || true
rm -f "${HOME:?}/Library/LaunchAgents/$LABEL.plist"
rm -f "${HOME:?}/Library/Application Support/InstantSpaces/instant-spaces"
rmdir "$DEST_DIR" 2>/dev/null || true
echo "removed $LABEL"
echo "log file left in place: ${HOME:?}/Library/Logs/instant-spaces.log"
