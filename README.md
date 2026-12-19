# instant-spaces

A small macOS tool for Apple Silicon. It runs in the background with no window and makes space switching instant, with no slide animation.

## Credit

The core comes from [jurplel/InstantSpaceSwitcher](https://github.com/jurplel/InstantSpaceSwitcher), used without changes in `vendor/iss/`. It is under the MIT license. See `vendor/iss/LICENSE` for the full notice. The rest is MIT too, see `LICENSE`.

## What it does

- Three-finger swipe left or right switches spaces at once.
- ⌃← and ⌃→ switch spaces at once.

## Install

```sh
make install IDENTITY=-
```

`IDENTITY=-` signs ad hoc. To sign with your own Developer ID, pass `IDENTITY="Developer ID Application: …"`.

This builds and signs the binary, copies it to `~/Library/Application Support/InstantSpaces/instant-spaces`, copies the LaunchAgent to `~/Library/LaunchAgents/`, and starts it.

## One-time Accessibility step

1. Open System Settings > Privacy & Security > Accessibility.
2. Click +.
3. Press ⇧⌘G and paste `~/Library/Application Support/InstantSpaces/instant-spaces`.
4. Pick `instant-spaces` and turn it on.

Until you do this, the tool logs that it has no permission and launchd tries again every 10 seconds.

With a Developer ID, a new build installed over the old one keeps this permission. With `IDENTITY=-`, each rebuild needs the permission turned off and on again.

## Check

```sh
"$HOME/Library/Application Support/InstantSpaces/instant-spaces" --check
tail -f ~/Library/Logs/instant-spaces.log
```

`--check` prints if the permission is on and the current space number, space count and display.

## Turn off and on

Turn off now:

```sh
launchctl bootout gui/$(id -u)/studio.vinena.instant-spaces
```

Turn back on:

```sh
launchctl bootstrap gui/$(id -u) ~/Library/LaunchAgents/studio.vinena.instant-spaces.plist
```

## Uninstall

```sh
make uninstall
```

This removes the LaunchAgent and the binary. The log file stays in `~/Library/Logs/instant-spaces.log`.

## Settings

Set these in the `EnvironmentVariables` key of the plist:

- `INSTANT_SPACES_HOTKEYS=0` turns off the ⌃← and ⌃→ shortcuts. The swipe stays on.
- `INSTANT_SPACES_SPEED=<number>` sets the gesture speed. It must be greater than 0.

## Speed

By default the switch is instant. You can make the swipe slide instead. A higher number gives a faster slide. The upstream values are:

- `40`: normal speed.
- `80`: the fastest preset.
- `2000`: instant. This is the default.

Change it:

```sh
defaults write studio.vinena.instant-spaces gestureSpeed -float 200 && launchctl kickstart -k gui/$(id -u)/studio.vinena.instant-spaces
```

Go back to instant:

```sh
defaults delete studio.vinena.instant-spaces gestureSpeed && launchctl kickstart -k gui/$(id -u)/studio.vinena.instant-spaces
```

The `gestureSpeed` default wins over `INSTANT_SPACES_SPEED`. The log shows which value is in use.

This only has an effect on macOS 26 and earlier. On macOS 27 the upstream code uses a fixed fling and ignores the speed.
