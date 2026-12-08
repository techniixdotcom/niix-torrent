# Changes

## 2.0.0

### Platforms

- Linux version, packaged as a Flatpak with desktop entry, AppStream metadata,
  icons and `.torrent` / `magnet:` handlers.
- Windows installer and uninstaller built with Inno Setup 7: all-users or
  per-user install, file and magnet associations, firewall rule, start with
  Windows, silent mode, upgrade in place and removal of the old MSI install.
- `build.cmd` / `./build.sh` download every tool and library they need and
  build the setup executable or the Flatpak.

### Interface

- Dark and light themes in the NiiX style, following the system by default.
- Tab bars, status bar, progress bars and piece map redrawn to match the theme
  on both platforms.
- Filter bar with a hint, Esc to clear and clear error messages.
- Drag and drop `.torrent` files onto the window.
- Minimise and close to the notification area on Windows and Linux.
- Help > Check for update checks the latest GitHub release.

### Engine

- libtorrent 2.1.3, Boost 1.92, wxWidgets 3.3.4, fmt 12.2, nlohmann/json 3.12.
- Built without WebTorrent, I2P and libtorrent's internal logging, which the
  client does not use.
- Four disk threads and a 32 MB write queue by default.

### Footprint

- Translations, migrations and icons are compiled into the executable; there
  is no separate translation database anymore.
- The filter language is parsed by a small hand-written parser instead of the
  ANTLR runtime.
- Logging no longer depends on Boost.Log.
- The plugin interface, the Windows-only updater plugin and the crash
  reporter were removed.
- Release builds are optimised for size, with unused code removed at link time.

### Fixes

- Peers list stayed empty on Linux.
- Progress bars did not stretch with their column.
- Preferences ignored the app theme on desktops with a dark GTK theme.
- Crash on the second start after the column layout had been saved.
- "Failed to run database migrations" with databases created by 1.x.
