# Backups page

`umbriel-settings --page backups` lists timestamped snapshots from
`$XDG_STATE_HOME/umbriel-settings/backups/`.

- New backups record their original target path in a `.meta` sidecar; older backups without metadata are listed but can only be deleted.
- **Restore** backs up the current target, writes the snapshot content back, and reloads the configuration when there are no pending edits.
- **Delete** requires a second confirmation click and removes the snapshot and its metadata sidecar.

[All pages](README.md)
