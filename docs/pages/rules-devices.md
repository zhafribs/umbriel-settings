# Rules & Devices page

`umbriel-settings --page rulesdevices` edits managed `[[layer_rule]]`,
`[[scratchpad]]`, `[[input.device]]` and `[[security_context_rule]]` entries.

- Tabs select Layer Rules, Scratchpads, Input Devices, Security Rules, and Environment. Each tab lists managed entries from `umbriel-settings.toml` and inherited/effective entries from base includes; inherited entries are read-only. Environment edits `[environment]` string variables.
- **Add** creates a draft in the editor; **Edit** and **Delete** act on managed entries. Fields come from the live `umbriel config schema --json` leaves for the selected table, with Clear buttons to return to inherited behavior.
- The Layer Rules tab lists open layer-shell surfaces from `umbriel layers --json` and refreshes automatically; **Use** fills the exact `match.namespace` regex into the rule draft.
- Saved edits stay staged in the shared managed override file until **Apply** (reviewed like every other page).
- **Reset Page** stages removal of all managed entries for the selected tab.

[All pages](README.md)
