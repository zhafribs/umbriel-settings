# Autostart page

`umbriel-settings --page autostart` edits the startup command list.

- Commands run once when Umbriel starts and are stored as a managed `general.autostart` string array.
- The managed list replaces the inherited list. The first add/remove/reorder creates a managed copy; removing the last command stores an explicit empty list that suppresses the inherited list.
- The list editor supports free-form commands, removal, and drag reordering.
- **Reset Page** (in the filter row, with confirmation) removes the managed override and restores the inherited list after Apply.
- Applied changes require the next Umbriel startup or restart.

[All pages](README.md)
