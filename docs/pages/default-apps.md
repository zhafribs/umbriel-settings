# Default Apps page

`umbriel-settings --page defaultapps` manages MIME defaults for common categories.

- Only `$XDG_CONFIG_HOME/mimeapps.list` is written. Lower-precedence mimeapps files remain read-only inputs.
- Desktop-entry discovery reads `$XDG_DATA_HOME/applications` and each `$XDG_DATA_DIRS/applications`, including nested IDs. `NoDisplay` entries are selectable with a badge; `TryExec`, `OnlyShowIn`, and `NotShowIn` are not used to filter candidates.
- Categories cover browsers, mail, files, editors, images, video, audio, PDFs, and archives. Each category shows its current choice, or “Automatic” with the effective fallback.
- Changing a category writes the selected app ID for the category’s primary MIME and any secondary MIME the app declares. **Automatic** removes that category’s MIME keys; **Reset Page** in the filter row (with confirmation) removes every category MIME key from the writable file.
- Lower-precedence and desktop-specific `<desktop>-mimeapps.list` files are never edited. If a desktop-specific file exists, it can override the generic config-home file and the page shows a warning.
- App icons use the effective GTK icon theme and fall back to a generic glyph.
- Apply combines mimeapps edits with icon/cursor edits in one preflighted external write batch. Default-app changes do not publish Umbriel TOML or trigger a config reload by themselves.

[All pages](README.md)
