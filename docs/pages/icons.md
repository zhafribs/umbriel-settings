# Icons page

`umbriel-settings --page icons` manages the desktop icon theme across GTK, Qt/KDE, and GSettings.

- Discovers themes from `$XDG_DATA_HOME/icons`, `~/.icons`, and each `$XDG_DATA_DIRS/icons` by reading `index.theme`.
- Shows the effective theme and its source (GSettings, GTK 3, or GTK 4), plus the detected GTK, Qt 5ct/Qt 6ct, and KDE targets.
- Theme rows include a four-icon preview, name, ID, and Current, Hidden, or Missing badges. Hidden themes stay out of the list unless they are current or selected.
- **System default** stages removal of the GTK/Qt/KDE icon keys and a GSettings reset.
- Selecting a theme stages `gtk-icon-theme-name` in `gtk-3.0/settings.ini` and `gtk-4.0/settings.ini`, `icon_theme` in detected Qt configs, `Theme` in `kdeglobals` when present, `Net/IconThemeName` in `xsettingsd/xsettingsd.conf` when present, and the `org.gnome.desktop.interface icon-theme` GSettings key.
- Icon edits are preflighted and backed up; unsafe symlinks and read-only files are refused safely.
- **Apply** validates any pending Umbriel TOML first, writes external icon targets, applies GSettings, and only then publishes TOML. An icons-only Apply does not reload Umbriel.

[All pages](README.md)
