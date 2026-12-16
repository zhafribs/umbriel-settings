# Development

Building, running, and testing locally.

# Build and install with Nix


Nothing is installed into `/usr` or `~/.local`. The script builds with Nix, then installs the result into the user's Nix profile. It also runs `git add -A` first so the local path flake sees new files.

```sh
./build-nix.sh
umbriel-settings
```

To use a separate profile:

```sh
UMBRIEL_SETTINGS_PROFILE="$HOME/.local/state/nix/profiles/umbriel-settings" ./build-nix.sh
```

# Development


```sh
nix develop
meson setup build
meson compile -C build
./build/umbriel-settings
```

`nix develop` sets `UMBRIEL_SETTINGS_ASSETS_DIR` and `UMBRIEL_SETTINGS_LIBRARY_ASSETS_DIR` so the source tree runs without installation.

Tests run inside the development shell: configure with `meson setup build -Dtests=enabled --reconfigure` and run `meson test -C build --print-errorlogs`. The Nix package intentionally keeps tests disabled.
