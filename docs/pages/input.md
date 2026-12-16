# Input page

`umbriel-settings --page input` is driven by the same runtime schema.

- Curated sections: Keyboard, Pointer & focus, Mouse, Touchpad, Tablet, Touch, Cursor behavior, and Drag edge scroll.
- Nullable device values use an explicit **Device default** choice. Booleans show Device default / Off / On; enums prepend Device default; numbers use Default / Custom with the scalar control only when a value exists.
- Strings submit on Enter or focus loss; empty input returns to the device default. Acceleration profiles accept `flat`, `adaptive`, or a custom curve.
- Float arrays accept comma or space separated numbers and report malformed input without staging it.
- Touchpad scroll factor has a dedicated Default / Uniform / Per-axis control. Per-axis writes a table with `horizontal` and `vertical`.
- Rows show Override, Pending reset, Not active, or Staged badges, and search filters by label, path, or description. **Overridden** limits the page to managed rows.
- Cursor theme and size stay on the Cursors page. Per-device `[[input.device]]` rules are reported but remain file-managed.
- **Reset Page** (in the filter row, with confirmation) removes `input.*` leaves while keeping `input.cursor.theme`, `input.cursor.size`, and per-device rules.
- **Apply** uses the normal validated publish/reload flow and refreshes the effective Input snapshot and saved baseline afterward.

[All pages](README.md)
