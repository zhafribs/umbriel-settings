#include "core/schema/schema_meta.h"

#include <cctype>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {

  using schema_meta::FieldMeta;

  const std::unordered_map<std::string, FieldMeta>& appearanceMeta() {
    static const std::unordered_map<std::string, FieldMeta> kMeta{
        {"appearance.border_width",
         {.label = "Border width", .unit = "px", .description = "Thickness of the focused window border."}},
        {"appearance.outer_border_width",
         {.label = "Outer border width", .unit = "px", .description = "Additional border around the whole window."}},
        {"appearance.corner_radius",
         {.label = "Corner radius", .unit = "px", .description = "Window corner rounding."}},
        {"appearance.corner_shape",
         {.label = "Corner shape", .unit = "",
          .description = "Smooth eases corners out of straight edges; Circular uses plain circular arcs. "
                         "Full-radius corners stay circular."}},
        {"appearance.drag_opacity",
         {.label = "Drag opacity", .unit = "", .description = "Opacity while a window is being dragged."}},
        {"appearance.opaque_fullscreen",
         {.label = "Opaque fullscreen", .unit = "", .description = "Disable transparency for fullscreen windows."}},
        {"appearance.prefer_no_csd",
         {.label = "Prefer no CSD", .unit = "", .description = "Ask clients to avoid client-side decorations."}},

        {"appearance.blur.enabled",
         {.label = "Blur", .unit = "", .description = "Enable background blur."}},
        {"appearance.blur.optimized",
         {.label = "Optimized blur", .unit = "", .description = "Use the optimized blur path."}},
        {"appearance.blur.client_requests",
         {.label = "Client blur requests", .unit = "", .description = "Allow clients to request background blur."}},
        {"appearance.blur.passes",
         {.label = "Blur passes", .unit = "", .description = "Number of blur passes."}},
        {"appearance.blur.radius",
         {.label = "Blur radius", .unit = "px", .description = "Blur kernel radius."}},
        {"appearance.blur.noise",
         {.label = "Blur noise", .unit = "", .description = "Noise added to blurred regions."}},
        {"appearance.blur.brightness",
         {.label = "Blur brightness", .unit = "", .description = "Brightness adjustment for blurred regions."}},
        {"appearance.blur.contrast",
         {.label = "Blur contrast", .unit = "", .description = "Contrast adjustment for blurred regions."}},
        {"appearance.blur.saturation",
         {.label = "Blur saturation", .unit = "", .description = "Saturation adjustment for blurred regions."}},

        {"appearance.shadow.enabled",
         {.label = "Shadow", .unit = "", .description = "Enable window shadows."}},
        {"appearance.shadow.softness",
         {.label = "Shadow softness", .unit = "px", .description = "Softness of the window shadow."}},
        {"appearance.shadow.offset_x",
         {.label = "Shadow X offset", .unit = "px", .description = "Horizontal shadow offset."}},
        {"appearance.shadow.offset_y",
         {.label = "Shadow Y offset", .unit = "px", .description = "Vertical shadow offset."}},

        {"appearance.title_bar.mode",
         {.label = "Title bar mode", .unit = "", .description = "When the compositor draws a title bar."}},
        {"appearance.title_bar.height",
         {.label = "Title bar height", .unit = "px", .description = "Height of compositor title bars."}},
        {"appearance.title_bar.font",
         {.label = "Title bar font", .unit = "", .description = "Font used by compositor title bars."}},
        {"appearance.title_bar.title_align",
         {.label = "Title alignment", .unit = "", .description = "Alignment of the title text."}},
        {"appearance.title_bar.button_position",
         {.label = "Button position", .unit = "", .description = "Side of the title bar used by buttons."}},
        {"appearance.title_bar.buttons",
         {.label = "Title bar buttons", .unit = "", .description = "Ordered title bar buttons."}},
        {"appearance.title_bar.button_size",
         {.label = "Button size", .unit = "px", .description = "Size of title bar buttons."}},
        {"appearance.title_bar.button_gap",
         {.label = "Button gap", .unit = "px", .description = "Space between title bar buttons."}},
        {"appearance.title_bar.button_padding",
         {.label = "Button padding", .unit = "px", .description = "Padding inside title bar buttons."}},
        {"appearance.title_bar.button_corner_radius",
         {.label = "Button corner radius", .unit = "px", .description = "Corner rounding for title bar buttons."}},
        {"appearance.title_bar.button_glyph",
         {.label = "Button glyph", .unit = "", .description = "When title bar button glyphs are shown."}},
        {"appearance.title_bar.button_glyph_size",
         {.label = "Button glyph size", .unit = "px", .description = "Size of title bar button glyphs."}},
        {"appearance.title_bar.button_glyph_stroke",
         {.label = "Button glyph stroke", .unit = "px", .description = "Stroke width of title bar button glyphs."}},
        {"appearance.title_bar.button_background",
         {.label = "Button background", .unit = "", .description = "Draw backgrounds behind title bar buttons."}},

        {"appearance.tab_bar.visible",
         {.label = "Show tab bar", .unit = "", .description = "Show the tab bar."}},
        {"appearance.tab_bar.hide_when_single",
         {.label = "Hide with one tab", .unit = "",
          .description = "Hide the tab bar when only one tab is open."}},
        {"appearance.tab_bar.position",
         {.label = "Tab bar position", .unit = "", .description = "Where the tab bar is placed."}},
        {"appearance.tab_bar.attach",
         {.label = "Bar attachment", .unit = "",
          .description = "How the bar meets its window: None keeps a gap, Joined meets the window border, "
                         "Framed shares one border with the window."}},
        {"appearance.tab_bar.height",
         {.label = "Tab bar height", .unit = "px", .description = "Height of the tab bar."}},
        {"appearance.tab_bar.font",
         {.label = "Tab bar font", .unit = "", .description = "Font used by the tab bar."}},
        {"appearance.tab_bar.title_format",
         {.label = "Tab title format", .unit = "", .description = "Format string used for tab titles."}},
        {"appearance.tab_bar.title_align",
         {.label = "Tab title alignment", .unit = "", .description = "Alignment of tab titles."}},
        {"appearance.tab_bar.padding",
         {.label = "Tab bar padding", .unit = "px", .description = "Padding around the tab bar."}},
        {"appearance.tab_bar.tab_gap",
         {.label = "Tab gap", .unit = "px", .description = "Space between tabs."}},
        {"appearance.tab_bar.gap",
         {.label = "Tab bar gap", .unit = "px", .description = "Space between the tab bar and content."}},
        {"appearance.tab_bar.corner_radius",
         {.label = "Tab corner radius", .unit = "px", .description = "Corner rounding for tabs."}},
        {"appearance.tab_bar.max_tabs",
         {.label = "Maximum tabs", .unit = "", .description = "Maximum tabs before overflow handling."}},
        {"appearance.tab_bar.overflow",
         {.label = "Tab overflow", .unit = "", .description = "How overflowing tabs behave."}},
    };
    return kMeta;
  }

  const std::unordered_map<std::string, FieldMeta>& inputMeta() {
    static const std::unordered_map<std::string, FieldMeta> kMeta{
        {"input.keyboard.layout",
         {.label = "Layout", .unit = "", .description = "XKB layout used by the compositor."}},
        {"input.keyboard.variant",
         {.label = "Variant", .unit = "", .description = "XKB variant for the selected layout."}},
        {"input.keyboard.model",
         {.label = "Model", .unit = "", .description = "XKB keyboard model."}},
        {"input.keyboard.options",
         {.label = "Options", .unit = "", .description = "Comma-separated XKB options."}},
        {"input.keyboard.repeat_rate",
         {.label = "Repeat rate", .unit = "Hz", .description = "Key repeat rate in keys per second."}},
        {"input.keyboard.repeat_delay",
         {.label = "Repeat delay", .unit = "ms", .description = "Delay before key repeat starts."}},
        {"input.keyboard.numlock_toggle",
         {.label = "Num Lock toggle", .unit = "", .description = "Toggle Num Lock when the keyboard is connected."}},
        {"input.keyboard.track_layout",
         {.label = "Track layout", .unit = "", .description = "Scope used for per-window keyboard layouts."}},

        {"input.focus.follows_mouse",
         {.label = "Focus follows mouse", .unit = "", .description = "How pointer movement changes focus."}},
        {"input.focus.follows_mouse_max_scroll",
         {.label = "Maximum scroll distance", .unit = "px",
          .description = "Pointer distance allowed before focus follows the mouse."}},
        {"input.focus.hover_raises",
         {.label = "Hover raises", .unit = "", .description = "Raise windows when the pointer hovers over them."}},
        {"input.focus.hover_raise_delay_ms",
         {.label = "Hover raise delay", .unit = "ms", .description = "Delay before hovering raises a window."}},
        {"input.focus.refocus_raises",
         {.label = "Refocus raises", .unit = "", .description = "Raise a window when it regains focus."}},
        {"input.tiled_edge_resize",
         {.label = "Tiled edge resize", .unit = "", .description = "Allow resizing tiled windows by dragging their edges."}},
        {"input.x11_input_allow",
         {.label = "Allow X11 input", .unit = "", .description = "Allow X11 clients to receive input events."}},
        {"input.client_window_drag",
         {.label = "Client window drag", .unit = "", .description = "Allow clients to request interactive window dragging."}},
        {"input.middle_click_paste",
         {.label = "Middle click paste", .unit = "", .description = "Paste the primary selection with a middle click."}},
        {"input.mod_right_double_click",
         {.label = "Mod right double click", .unit = "",
          .description = "Action for a double click of Mod plus the right mouse button."}},
        {"input.window_drag_toggle",
         {.label = "Window drag toggle", .unit = "",
          .description = "Toggle floating or pinned state when dragging with Mod."}},

        {"input.mouse.sensitivity",
         {.label = "Sensitivity", .unit = "", .description = "Pointer sensitivity factor."}},
        {"input.mouse.accel_profile",
         {.label = "Acceleration profile", .unit = "",
          .description = "Pointer acceleration profile; custom curves are allowed."}},
        {"input.mouse.natural_scroll",
         {.label = "Natural scroll", .unit = "", .description = "Invert vertical scrolling."}},
        {"input.mouse.left_handed",
         {.label = "Left handed", .unit = "", .description = "Swap the primary and secondary mouse buttons."}},
        {"input.mouse.scroll_button",
         {.label = "Scroll button", .unit = "", .description = "Button used for scrolling when held."}},
        {"input.mouse.scroll_button_lock",
         {.label = "Scroll button lock", .unit = "",
          .description = "Keep scroll-button mode active until pressed again."}},
        {"input.mouse.scroll_factor",
         {.label = "Scroll factor", .unit = "", .description = "Scroll speed factor for the mouse."}},

        {"input.touchpad.enabled",
         {.label = "Touchpad", .unit = "", .description = "Enable the touchpad."}},
        {"input.touchpad.tap",
         {.label = "Tap to click", .unit = "", .description = "Tap to click."}},
        {"input.touchpad.tap_and_drag",
         {.label = "Tap and drag", .unit = "", .description = "Tap and drag to select."}},
        {"input.touchpad.drag_lock",
         {.label = "Drag lock", .unit = "", .description = "Keep dragging after a tap-and-drag gesture."}},
        {"input.touchpad.natural_scroll",
         {.label = "Natural scroll", .unit = "", .description = "Invert vertical touchpad scrolling."}},
        {"input.touchpad.left_handed",
         {.label = "Left handed", .unit = "", .description = "Swap touchpad button mapping."}},
        {"input.touchpad.disable_while_typing",
         {.label = "Disable while typing", .unit = "", .description = "Disable the touchpad while typing."}},
        {"input.touchpad.disable_on_external_mouse",
         {.label = "Disable with mouse", .unit = "",
          .description = "Disable the touchpad when a mouse is connected."}},
        {"input.touchpad.accel_profile",
         {.label = "Acceleration profile", .unit = "",
          .description = "Touchpad acceleration profile; custom curves are allowed."}},
        {"input.touchpad.sensitivity",
         {.label = "Sensitivity", .unit = "", .description = "Touchpad sensitivity factor."}},
        {"input.touchpad.scroll_factor",
         {.label = "Scroll factor", .unit = "", .description = "Touchpad scroll speed, uniform or per axis."}},
        {"input.touchpad.scroll_method",
         {.label = "Scroll method", .unit = "", .description = "Touchpad scrolling method."}},
        {"input.touchpad.click_method",
         {.label = "Click method", .unit = "", .description = "Touchpad click method."}},
        {"input.touchpad.tap_button_map",
         {.label = "Tap button map", .unit = "", .description = "Button order produced by two-finger taps."}},

        {"input.tablet.calibration_matrix",
         {.label = "Calibration matrix", .unit = "", .description = "Calibration matrix for the tablet."}},
        {"input.tablet.enabled",
         {.label = "Tablet", .unit = "", .description = "Enable the tablet."}},
        {"input.tablet.left_handed",
         {.label = "Left handed", .unit = "", .description = "Swap tablet stylus buttons."}},
        {"input.tablet.map_to_focused_output",
         {.label = "Map to focused output", .unit = "",
          .description = "Map the tablet to the focused output."}},
        {"input.tablet.map_to_focused_window",
         {.label = "Map to focused window", .unit = "",
          .description = "Map the tablet to the focused window."}},
        {"input.tablet.map_to_output",
         {.label = "Map to output", .unit = "", .description = "Output the tablet is mapped to."}},

        {"input.touch.enabled",
         {.label = "Touch", .unit = "", .description = "Enable touch input."}},
        {"input.touch.map_to_output",
         {.label = "Map to output", .unit = "", .description = "Output touch input is mapped to."}},

        {"input.cursor.hardware_cursor",
         {.label = "Hardware cursor", .unit = "", .description = "Use the hardware cursor plane when available."}},
        {"input.cursor.follows_focus",
         {.label = "Follows focus", .unit = "", .description = "Move the cursor when focus changes."}},
        {"input.cursor.hide_when_typing",
         {.label = "Hide while typing", .unit = "", .description = "Hide the cursor while typing."}},
        {"input.cursor.hide_on_touch",
         {.label = "Hide on touch", .unit = "", .description = "Hide the cursor on touch input."}},
        {"input.cursor.hide_timeout_ms",
         {.label = "Hide timeout", .unit = "ms", .description = "Delay before the cursor is hidden."}},
        {"input.cursor.warp_on_open",
         {.label = "Warp on open", .unit = "", .description = "Move the pointer to a newly opened window."}},

        {"input.touchpad.gestures.three_finger.up",
         {.label = "Three-finger up", .unit = "", .description = "Action for a three-finger swipe up."}},
        {"input.touchpad.gestures.three_finger.down",
         {.label = "Three-finger down", .unit = "", .description = "Action for a three-finger swipe down."}},
        {"input.touchpad.gestures.three_finger.left",
         {.label = "Three-finger left", .unit = "", .description = "Action for a three-finger swipe left."}},
        {"input.touchpad.gestures.three_finger.right",
         {.label = "Three-finger right", .unit = "", .description = "Action for a three-finger swipe right."}},
        {"input.touchpad.gestures.four_finger.up",
         {.label = "Four-finger up", .unit = "", .description = "Action for a four-finger swipe up."}},
        {"input.touchpad.gestures.four_finger.down",
         {.label = "Four-finger down", .unit = "", .description = "Action for a four-finger swipe down."}},
        {"input.touchpad.gestures.four_finger.left",
         {.label = "Four-finger left", .unit = "", .description = "Action for a four-finger swipe left."}},
        {"input.touchpad.gestures.four_finger.right",
         {.label = "Four-finger right", .unit = "", .description = "Action for a four-finger swipe right."}},

        {"input.drag_edge_scroll.enabled",
         {.label = "Drag edge scroll", .unit = "", .description = "Scroll by dragging at the workspace edge."}},
        {"input.drag_edge_scroll.trigger_zone",
         {.label = "Trigger zone", .unit = "px", .description = "Edge zone width that starts drag scrolling."}},
        {"input.drag_edge_scroll.delay_ms",
         {.label = "Delay", .unit = "ms", .description = "Delay before drag scrolling starts."}},
        {"input.drag_edge_scroll.max_speed",
         {.label = "Maximum speed", .unit = "px/s", .description = "Maximum drag-scroll speed."}},
    };
    return kMeta;
  }

  const std::unordered_map<std::string, FieldMeta>& layoutMeta() {
    static const std::unordered_map<std::string, FieldMeta> kMeta{
        {"layout.mode",
         {.label = "Layout mode", .unit = "",
          .description = "Global layout used by outputs without an override."}},
        {"layout.gap",
         {.label = "Gap", .unit = "px", .description = "Gap between tiled windows."}},
        {"layout.client_maximize",
         {.label = "Client maximize", .unit = "",
          .description = "How clients that request maximization are tiled."}},
        {"layout.extent_presets",
         {.label = "Extent presets", .unit = "",
          .description = "Extent fractions offered when resizing tiled windows."}},
        {"layout.new_exits_fullscreen",
         {.label = "New windows exit fullscreen", .unit = "",
          .description = "Where newly opened windows exit fullscreen."}},

        {"layout.scrolling.center_underfull_strip",
         {.label = "Center underfull strip", .unit = "", .description = "Center a strip that is not full."}},
        {"layout.scrolling.center_focused",
         {.label = "Center focused", .unit = "", .description = "When to center the focused window."}},
        {"layout.scrolling.center_on_overview_select",
         {.label = "Center on overview select", .unit = "",
          .description = "Center the selected workspace in the overview."}},
        {"layout.scrolling.default_extent_fraction",
         {.label = "Default extent fraction", .unit = "",
          .description = "Default extent for scrolling windows."}},
        {"layout.scrolling.scroll_step",
         {.label = "Scroll step", .unit = "px", .description = "Distance moved per scroll step."}},

        {"layout.dwindle.preserve_split",
         {.label = "Preserve split", .unit = "",
          .description = "Keep the existing split when a window closes."}},
        {"layout.dwindle.new_toward_cursor",
         {.label = "New toward cursor", .unit = "", .description = "Open new windows toward the cursor."}},

        {"layout.master.position",
         {.label = "Master position", .unit = "",
          .description = "Side of the screen used by the master column."}},
        {"layout.master.default_width_fraction",
         {.label = "Default width fraction", .unit = "", .description = "Width of the master column."}},
        {"layout.master.new_on_top",
         {.label = "New on top", .unit = "", .description = "Place new windows at the top of the stack."}},
        {"layout.master.new_becomes_master",
         {.label = "New becomes master", .unit = "", .description = "Make new windows the master."}},

        {"layout.stacking.drop_zones",
         {.label = "Drop zones", .unit = "", .description = "Show drop zones while dragging windows."}},
        {"layout.stacking.drop_zone_actions.top",
         {.label = "Drop zone: top", .unit = "", .description = "Action when dropping on the top zone."}},
        {"layout.stacking.drop_zone_actions.bottom",
         {.label = "Drop zone: bottom", .unit = "", .description = "Action when dropping on the bottom zone."}},
        {"layout.stacking.drop_zone_actions.left",
         {.label = "Drop zone: left", .unit = "", .description = "Action when dropping on the left zone."}},
        {"layout.stacking.drop_zone_actions.right",
         {.label = "Drop zone: right", .unit = "", .description = "Action when dropping on the right zone."}},
        {"layout.stacking.drop_zone_actions.top_left",
         {.label = "Drop zone: top left", .unit = "", .description = "Action when dropping on the top-left zone."}},
        {"layout.stacking.drop_zone_actions.top_right",
         {.label = "Drop zone: top right", .unit = "", .description = "Action when dropping on the top-right zone."}},
        {"layout.stacking.drop_zone_actions.bottom_left",
         {.label = "Drop zone: bottom left", .unit = "", .description = "Action when dropping on the bottom-left zone."}},
        {"layout.stacking.drop_zone_actions.bottom_right",
         {.label = "Drop zone: bottom right", .unit = "", .description = "Action when dropping on the bottom-right zone."}},

        {"layout.tabs.default_display",
         {.label = "Default display", .unit = "", .description = "Display mode for new tab groups."}},
        {"layout.tabs.new_tab_position",
         {.label = "New tab position", .unit = "", .description = "Where new tabs are inserted."}},
        {"layout.tabs.wrap_focus",
         {.label = "Wrap focus", .unit = "", .description = "Wrap focus across tab edges."}},
        {"layout.tabs.scroll_switches_tabs",
         {.label = "Scroll switches tabs", .unit = "",
          .description = "Scroll on the tab bar to switch tabs."}},
        {"layout.tabs.middle_click_closes",
         {.label = "Middle click closes", .unit = "", .description = "Close tabs with a middle click."}},

        {"layout.struts.left",
         {.label = "Left strut", .unit = "px", .description = "Reserved space on the left edge."}},
        {"layout.struts.right",
         {.label = "Right strut", .unit = "px", .description = "Reserved space on the right edge."}},
        {"layout.struts.top",
         {.label = "Top strut", .unit = "px", .description = "Reserved space on the top edge."}},
        {"layout.struts.bottom",
         {.label = "Bottom strut", .unit = "px", .description = "Reserved space on the bottom edge."}},

        {"workspaces.back_and_forth",
         {.label = "Back and forth", .unit = "",
          .description = "Toggle between the current and previous workspace."}},
        {"workspaces.cross_output_switch",
         {.label = "Cross-output switch", .unit = "",
          .description = "Whether switching workspace moves focus or pulls the workspace."}},
        {"workspaces.empty_above",
         {.label = "Empty above", .unit = "",
          .description = "Keep an empty workspace above occupied ones."}},
        {"workspaces.skip_empty",
         {.label = "Skip empty", .unit = "", .description = "Skip empty workspaces when switching."}},

        {"overview.background_blur",
         {.label = "Background blur", .unit = "", .description = "Blur the background behind the overview."}},
        {"overview.close_buttons",
         {.label = "Close buttons", .unit = "", .description = "Show close buttons on overview cards."}},
        {"overview.right_button_pan",
         {.label = "Right button pan", .unit = "", .description = "Pan the overview with the right mouse button."}},
        {"overview.spread.all_outputs",
         {.label = "Spread: all outputs", .unit = "", .description = "Spread workspaces across all outputs in overview."}},
        {"overview.spread.all_workspaces",
         {.label = "Spread: all workspaces", .unit = "", .description = "Spread all workspaces in overview."}},
        {"overview.spread.workspace_strip",
         {.label = "Spread: workspace strip", .unit = "", .description = "Spread the workspace strip in overview."}},
        {"overview.titles",
         {.label = "Titles", .unit = "", .description = "Show workspace titles in overview."}},
        {"overview.zoom",
         {.label = "Zoom", .unit = "", .description = "Overview zoom level."}},
        {"overview.scroll_factor_horizontal",
         {.label = "Horizontal scroll factor", .unit = "", .description = "Horizontal overview scroll speed."}},
        {"overview.scroll_factor_vertical",
         {.label = "Vertical scroll factor", .unit = "", .description = "Vertical overview scroll speed."}},
        {"overview.shortcuts",
         {.label = "Shortcuts", .unit = "", .description = "Show overview shortcut hints."}},
        {"overview.shortcut_keys",
         {.label = "Shortcut keys", .unit = "", .description = "Keys shown for overview shortcuts."}},
        {"overview.workspace_wallpaper",
         {.label = "Workspace wallpaper", .unit = "",
          .description = "Show the workspace wallpaper in the overview."}},
        {"overview.switcher.style",
         {.label = "Switcher style", .unit = "", .description = "Visual style of the window switcher."}},
        {"overview.switcher.show_app_icon",
         {.label = "Show app icon", .unit = "", .description = "Show application icons in the switcher."}},
        {"overview.switcher.show_caption",
         {.label = "Show caption", .unit = "", .description = "Show window captions in the switcher."}},
        {"overview.switcher.show_count",
         {.label = "Show count", .unit = "", .description = "Show the number of windows in each switcher group."}},
        {"overview.switcher.colorize_icons",
         {.label = "Colorize icons", .unit = "", .description = "Show colorized icons in the window switcher."}},
        {"overview.switcher.mru",
         {.label = "Most recent first", .unit = "", .description = "Order switcher entries by most recently used."}},
        {"overview.switcher.current_workspace_only",
         {.label = "Current workspace only", .unit = "",
          .description = "Show only windows on the current workspace."}},
        {"overview.switcher.show_all_outputs",
         {.label = "Show all outputs", .unit = "",
          .description = "Include windows from all outputs in the switcher."}},

        {"workspace[].layout.mode",
         {.label = "Layout mode", .unit = "", .description = "Layout applied to this workspace rule."}},
        {"workspace[].layout.gap",
         {.label = "Gap", .unit = "px", .description = "Gap between tiled windows for this rule."}},
        {"workspace[].layout.struts.left",
         {.label = "Left strut", .unit = "px", .description = "Reserved space on the left edge."}},
        {"workspace[].layout.struts.right",
         {.label = "Right strut", .unit = "px", .description = "Reserved space on the right edge."}},
        {"workspace[].layout.struts.top",
         {.label = "Top strut", .unit = "px", .description = "Reserved space on the top edge."}},
        {"workspace[].layout.struts.bottom",
         {.label = "Bottom strut", .unit = "px", .description = "Reserved space on the bottom edge."}},
        {"workspace[].layout.scrolling.default_extent_fraction",
         {.label = "Initial column fraction", .unit = "",
          .description = "Initial scrolling column fraction for this rule."}},
        {"workspace[].layout.master.position",
         {.label = "Master position", .unit = "",
          .description = "Side of the screen used by the master column."}},
        {"workspace[].layout.master.default_width_fraction",
         {.label = "Master width fraction", .unit = "",
          .description = "Width of the master column for this rule."}},
        {"workspace[].layout.dwindle.preserve_split",
         {.label = "Preserve split", .unit = "",
          .description = "Keep the existing split when a window closes."}},
        {"workspace[].layout.new_exits_fullscreen",
         {.label = "New fullscreen exits", .unit = "",
          .description = "Where newly opened windows exit fullscreen for this rule."}},

        {"output.<name>.layout.mode",
         {.label = "Layout mode", .unit = "",
          .description = "Per-output layout override; inherits the global mode when unset."}},
        {"output.<name>.layout.scrolling.default_extent_fraction",
         {.label = "Default extent fraction", .unit = "",
          .description = "Per-output scrolling extent; inherits the global value when unset."}},
        {"output.<name>.workspace_axis",
         {.label = "Workspace axis", .unit = "",
          .description = "Axis used to arrange workspaces on this output."}},
        {"output.<name>.cyclic_workspaces",
         {.label = "Cyclic workspaces", .unit = "",
          .description = "Wrap workspace navigation on this output."}},
    };
    return kMeta;
  }

  const std::unordered_map<std::string, FieldMeta>& hotCornerMeta() {
    static const std::unordered_map<std::string, FieldMeta> kMeta{
        {"hot_corners.top_left.enabled",
         {.label = "Enabled", .unit = "", .description = "Enable the top-left hot corner."}},
        {"hot_corners.top_left.delay_ms",
         {.label = "Delay", .unit = "ms", .description = "Delay before the top-left action runs."}},
        {"hot_corners.top_left.action",
         {.label = "Action", .unit = "",
          .description = "Umbriel action or spawn command for the top-left corner."}},
        {"hot_corners.top_right.enabled",
         {.label = "Enabled", .unit = "", .description = "Enable the top-right hot corner."}},
        {"hot_corners.top_right.delay_ms",
         {.label = "Delay", .unit = "ms", .description = "Delay before the top-right action runs."}},
        {"hot_corners.top_right.action",
         {.label = "Action", .unit = "",
          .description = "Umbriel action or spawn command for the top-right corner."}},
        {"hot_corners.bottom_left.enabled",
         {.label = "Enabled", .unit = "", .description = "Enable the bottom-left hot corner."}},
        {"hot_corners.bottom_left.delay_ms",
         {.label = "Delay", .unit = "ms", .description = "Delay before the bottom-left action runs."}},
        {"hot_corners.bottom_left.action",
         {.label = "Action", .unit = "",
          .description = "Umbriel action or spawn command for the bottom-left corner."}},
        {"hot_corners.bottom_right.enabled",
         {.label = "Enabled", .unit = "", .description = "Enable the bottom-right hot corner."}},
        {"hot_corners.bottom_right.delay_ms",
         {.label = "Delay", .unit = "ms", .description = "Delay before the bottom-right action runs."}},
        {"hot_corners.bottom_right.action",
         {.label = "Action", .unit = "",
          .description = "Umbriel action or spawn command for the bottom-right corner."}},
    };
    return kMeta;
  }

  bool containsInsensitive(std::string_view haystack, std::string_view needle) {
    if (needle.empty()) {
      return true;
    }
    const auto lower = [](char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); };
    for (std::size_t i = 0; i + needle.size() <= haystack.size(); ++i) {
      bool match = true;
      for (std::size_t j = 0; j < needle.size(); ++j) {
        if (lower(haystack[i + j]) != lower(needle[j])) {
          match = false;
          break;
        }
      }
      if (match) {
        return true;
      }
    }
    return false;
  }

  std::string titleCase(std::string_view text) {
    std::string result(text);
    bool capitalize = true;
    for (char& c : result) {
      if (c == '_' || c == '-') {
        c = ' ';
        capitalize = true;
        continue;
      }
      if (capitalize && c >= 'a' && c <= 'z') {
        c = static_cast<char>(c - ('a' - 'A'));
      }
      capitalize = c == ' ';
    }
    return result;
  }

  std::string lowerFirst(std::string text) {
    if (!text.empty() && text[0] >= 'A' && text[0] <= 'Z') {
      text[0] = static_cast<char>(text[0] + ('a' - 'A'));
    }
    return text;
  }

  std::string pathPhrase(std::string_view path) {
    std::string phrase;
    for (const char c : path) {
      if (c == '.' || c == '_' || c == '-') {
        if (!phrase.empty() && phrase.back() != ' ') {
          phrase += ' ';
        }
      } else {
        phrase += c;
      }
    }
    return phrase;
  }

  std::string autoDescription(std::string_view path, std::string_view label) {
    const std::string p(path);
    const auto leafOf = [](const std::string& value) {
      const std::size_t dot = value.rfind('.');
      return dot == std::string::npos ? value : value.substr(dot + 1);
    };
    const std::string leaf = leafOf(p);

    if (p.starts_with("animation.")) {
      if (p == "animation.beziers") {
        return "Named cubic Bezier curve presets; reference a name in any Curve field.";
      }
      if (p.starts_with("animation.beziers.")) {
        return "Named cubic Bezier preset using four values: x1,y1,x2,y2. Reference its name in any Curve field.";
      }
      if (p == "animation.springs") {
        return "Named spring presets; reference a name in any Curve field.";
      }
      if (p.starts_with("animation.springs.")) {
        if (leaf == "damping") {
          return "Spring damping: below 1 overshoots, 1 settles without overshoot, above 1 is slower.";
        }
        if (leaf == "stiffness") {
          return "Spring stiffness: higher values settle faster.";
        }
        return "Named spring preset; reference its name in any Curve field.";
      }
      if (p.starts_with("animation.windows_drag.")) {
        static const std::unordered_map<std::string, std::string> kDrag{
            {"physics", "Enable spring physics while dragging windows: the window bends, trails the pointer, then settles."},
            {"stiffness", "How strongly the dragged window returns to its normal shape (higher is stiffer)."},
            {"damping", "How quickly drag wobble dies down (lower is springier)."},
            {"coupling", "Rigidity between neighboring points of the dragged window (lower is more jelly-like)."},
            {"pointer_response", "How far pointer movement deforms the dragged window (0 keeps it rigid)."},
            {"max_displacement_px", "Maximum drag deformation in logical pixels."},
            {"settle_after_pause_s", "How long the dragged window must hold still before it snaps back to rest."},
        };
        if (const auto found = kDrag.find(leaf); found != kDrag.end()) {
          return found->second;
        }
      }
      const std::size_t restDot = p.find('.', std::string("animation.").size());
      const std::string group = restDot == std::string::npos
          ? "global"
          : p.substr(std::string("animation.").size(), restDot - std::string("animation.").size());
      static const std::unordered_map<std::string, std::string> kGroups{
          {"global", "animations"}, {"border", "window border animation"},
          {"dialogs", "modal dialog shade animation"}, {"dim_unfocused", "unfocused window dimming"},
          {"layers", "layer-shell surface animation"}, {"overview", "overview animation"},
          {"scratchpad", "scratchpad animation"}, {"windows_in", "window open animation"},
          {"windows_out", "window close animation"}, {"windows_minimize", "window minimize animation"},
          {"windows_move", "window move animation"}, {"windows_opacity", "window focus opacity animation"},
          {"windows_resize", "window resize animation"}, {"workspaces", "workspace switch animation"},
      };
      const auto groupFound = kGroups.find(group);
      const std::string subject = groupFound == kGroups.end() ? "animation" : groupFound->second;
      if (leaf == "enabled") {
        return group == "global" ? "Master switch for all animations." : "Enable or disable the " + subject + ".";
      }
      if (leaf == "duration_ms") {
        if (group == "global") {
          return "Default duration in milliseconds for non-spring curves; each event can override it.";
        }
        return "Duration of the " + subject + " in milliseconds; ignored when Curve is a spring.";
      }
      if (leaf == "curve") {
        if (group == "global") {
          return "Default curve for events without their own. Pick a preset, Spring, or Cubic Bézier; "
                 "springs set their own speed and ignore Duration. Custom… accepts other curve values.";
        }
        return "Curve for the " + subject
            + ". Pick a preset, Spring, or Cubic Bézier; springs set their own speed and ignore Duration. "
              "Custom… accepts other curve values.";
      }
      if (leaf == "workspace_curve") {
        return "Curve for overview filmstrip movement between workspaces with the wheel, keyboard, or touchpad. "
               "Springs carry gesture release velocity.";
      }
      if (leaf == "effect") {
        if (group == "workspaces") {
          return "Custom animation effect preset used with Reveal style (for example workspace_wipe). "
                 "Leave empty for built-in Slide.";
        }
        if (group == "windows_in" || group == "windows_out") {
          return "Optional custom animation effect preset. When set, it replaces Style and Scale for the " + subject + ".";
        }
        return "Optional custom animation effect preset for the " + subject + ". Leave empty for the built-in transition.";
      }
      if (leaf == "style") {
        if (group == "windows_in") {
          return "Built-in opening style: Popin (fade and grow from Scale), Zoom (fade and grow from 50%), Slide, "
                 "Fade, or None. Ignored when Effect is set.";
        }
        if (group == "windows_out") {
          return "Built-in closing style: Fade, Slide, Popin (fade and shrink to Scale), or Zoom (fade and shrink "
                 "to 50%). Ignored when Effect is set.";
        }
        if (group == "workspaces") {
          return "Workspace transition: Slide moves between workspaces; Reveal combines both workspaces with an "
                 "Effect shader preset.";
        }
        return "Visual style of the " + subject + ".";
      }
      if (leaf == "scale") {
        if (group == "windows_in") {
          return "Starting scale for Popin opening animation (1.0 = no shrink). Ignored for other styles and Effect.";
        }
        if (group == "windows_out") {
          return "Ending scale for Popin closing animation (1.0 = fade only). Ignored for other styles and Effect.";
        }
        if (group == "windows_minimize") {
          return "Scale the window shrinks to while minimizing (1.0 = fade only).";
        }
        return "Scale factor used by the " + subject + ".";
      }
      if (leaf == "dim") {
        if (group == "dialogs") {
          return "Opacity of the dark shade over a parent window while a modal dialog is attached (0 = none, 1 = black).";
        }
        if (group == "dim_unfocused") {
          return "Opacity of the dark shade over unfocused windows (0 = off). Borders and dialogs stay undimmed.";
        }
        if (group == "scratchpad") {
          return "Opacity of the dark layer over the desktop behind a visible scratchpad (0 = none, 1 = black).";
        }
        return "Dim amount used by the " + subject + ".";
      }
      if (leaf == "blur") {
        if (group == "scratchpad") {
          return "Blur the desktop behind a visible scratchpad. Needs appearance.blur enabled; stays active when "
                 "animations are off.";
        }
        return "Blur the background behind the " + subject + ".";
      }
      if (leaf == "blur_strength") {
        return "Blur strength behind a scratchpad: 0 = none, 1 = full appearance.blur strength.";
      }
      return "Controls the " + subject + ".";
    }

    if (p.starts_with("output.<name>.")) {
      static const std::unordered_map<std::string, std::string> kOutput{
          {"enabled", "Show this display in the desktop layout."},
          {"mode", "Resolution and refresh rate used by this display."},
          {"position", "X and Y position of this display in the desktop layout."},
          {"scale", "Scale factor applied to this display."},
          {"transform", "Rotation or flip applied to this display."},
          {"vrr", "Variable refresh rate policy for this display."},
          {"hdr", "HDR mode for this display."},
          {"bit_depth", "Color bit depth output for this display."},
          {"workspaces", "How this display manages its workspaces."},
          {"min_workspaces", "Minimum number of dynamic workspaces on this display."},
          {"cyclic_workspaces", "Wrap workspace switching at the first and last workspace."},
          {"focus_at_startup", "Focus this display when the session starts."},
          {"direct_scanout", "Allow direct scanout for fullscreen windows when possible."},
          {"tearing", "Allow tearing for fullscreen games."},
          {"color_profile", "Color profile source used by this display."},
          {"sdr_gamut", "SDR color gamut used for this display."},
          {"sdr_transfer", "SDR transfer function used for this display."},
          {"sdr_white", "SDR white level in nits."},
          {"screen_effect", "Effect preset applied to this display."},
          {"screen_cast_effect", "Effect preset used while this display is captured."},
          {"workspace_axis", "Direction workspaces are arranged on this display."},
          {"layout.mode", "Layout used on this display."},
          {"layout.scrolling.default_extent_fraction", "Default column width for scrolling on this display."},
      };
      if (const auto found = kOutput.find(leaf); found != kOutput.end()) {
        return found->second;
      }
    }

    if (p.starts_with("colors.")) {
      return "Theme color for " + pathPhrase(std::string_view(p).substr(std::string_view("colors.").size())) + ".";
    }

    if (p.starts_with("effects.")) {
      static const std::unordered_map<std::string, std::string> kEffects{
          {"border", "Effect preset or pool for focused window borders."},
          {"border_unfocused", "Draw the border effect on eligible unfocused windows."},
          {"cursor", "Effect preset applied to the cursor."},
          {"in_capture", "Include effects in screencopy and image-copy captures."},
          {"max_fps", "Maximum frame rate for animated effects; 0 uses no custom limit."},
          {"screen", "Effect preset applied to the whole screen."},
          {"screen_cast", "Effect preset applied while an output is captured."},
          {"window", "Effect preset applied to windows."},
      };
      if (const auto found = kEffects.find(leaf); found != kEffects.end()) {
        return found->second;
      }
      if (p.starts_with("effects.pool.")) {
        return "Reusable pool of effect presets.";
      }
      if (p.starts_with("effects.preset.")) {
        return "Custom effect preset configuration.";
      }
    }

    if (p.starts_with("window_rule[].")) {
      return "Window rule override for " + pathPhrase(std::string_view(p).substr(std::string_view("window_rule[].").size())) + ".";
    }
    if (p.starts_with("workspace[].")) {
      return "Workspace rule override for " + pathPhrase(std::string_view(p).substr(std::string_view("workspace[].").size())) + ".";
    }
    if (p.starts_with("layer_rule[].")) {
      return "Layer rule override for " + pathPhrase(std::string_view(p).substr(std::string_view("layer_rule[].").size())) + ".";
    }
    if (p.starts_with("scratchpad[].")) {
      return "Scratchpad setting for " + pathPhrase(std::string_view(p).substr(std::string_view("scratchpad[].").size())) + ".";
    }
    if (p.starts_with("security_context_rule[].")) {
      return "Security context rule setting for "
          + pathPhrase(std::string_view(p).substr(std::string_view("security_context_rule[].").size())) + ".";
    }
    if (p.starts_with("keybinds.")) {
      if (p.ends_with(".action")) {
        return "Action executed by this keybind.";
      }
      if (p.ends_with(".allow_when_inhibited")) {
        return "Allow this keybind while shortcuts are inhibited.";
      }
      if (p.ends_with(".allow_when_locked")) {
        return "Allow this keybind while the session is locked.";
      }
      if (p.ends_with(".cooldown_ms")) {
        return "Minimum time between repeated triggers in milliseconds.";
      }
      if (p.ends_with(".release")) {
        return "Trigger when the keys are released instead of pressed.";
      }
      if (p.ends_with(".repeat")) {
        return "Repeat this keybind while the keys are held.";
      }
      if (p.ends_with(".submap")) {
        return "Keybind submap that must be active for this binding.";
      }
      return "Keybind definition.";
    }
    if (p.starts_with("environment.")) {
      return "Environment variable passed to applications started by Umbriel.";
    }
    if (p.starts_with("global_shortcuts.")) {
      return "Keybinding override for a portal global shortcut.";
    }

    static const std::unordered_map<std::string, std::string> kExtra{
        {"workspaces.skip_empty", "Skip empty workspaces when switching."},
        {"input.mouse.scroll_factor.horizontal", "Horizontal scroll factor for the mouse."},
        {"input.mouse.scroll_factor.vertical", "Vertical scroll factor for the mouse."},
        {"input.touchpad.scroll_factor.horizontal", "Horizontal scroll factor for the touchpad."},
        {"input.touchpad.scroll_factor.vertical", "Vertical scroll factor for the touchpad."},
        {"input.cursor.theme", "Cursor theme used for this pointer."},
        {"input.cursor.size", "Cursor size in pixels."},
        {"general.mod_key", "Modifier used as the Mod placeholder in keybinds."},
        {"general.xwayland", "Start Xwayland lazily for X11 applications."},
        {"general.xwayland_primary_output", "Output treated as primary by Xwayland."},
        {"general.xwayland_native_resolution", "Expose physical resolution to X11 apps on scaled outputs."},
        {"general.xwayland_xsettings", "Share scale and cursor settings with X11 apps via XSETTINGS."},
        {"general.nvidia_sync_workaround", "Wait for GPU completion on composed NVIDIA outputs."},
        {"general.show_cheatsheet", "Show the keybind cheatsheet when Umbriel starts."},
        {"general.focus_on_activate", "Let activation requests focus and reveal their target window."},
        {"general.attach_modal_dialogs", "Keep dialog windows attached to their parent."},
        {"general.honor_restored_maximize", "Accept maximize requests made while a window opens."},
        {"general.autostart", "Programs started when Umbriel launches."},
        {"events.lid_close", "Command run when the laptop lid closes."},
        {"events.lid_open", "Command run when the laptop lid opens."},
        {"screencast.disable_dynamic_confirmation",
         "Apply screencast target changes immediately without a confirmation prompt."},
        {"screenshot.confirm_region", "Ask for confirmation after selecting a capture region."},
        {"screenshot.copy_to_clipboard", "Copy screenshots to the clipboard."},
        {"screenshot.freeze_screen", "Freeze the screen while selecting a region."},
        {"screenshot.path", "File path pattern for saved screenshots."},
        {"screenshot.save_to_file", "Save screenshots to disk."},
        {"screenshot.show_region_dimensions", "Show selection dimensions while capturing a region."},
        {"screenshot.show_region_hint", "Show instructions and shortcuts during region selection."},
        {"drm.ignored_devices", "DRM devices Umbriel ignores at startup."},
        {"drm.ignored_pci_addresses", "PCI addresses of DRM devices Umbriel ignores."},
        {"include.files", "Additional configuration files included by Umbriel."},
        {"include.optional.files", "Optional configuration files included when present."},
    };
    if (const auto found = kExtra.find(p); found != kExtra.end()) {
      return found->second;
    }
    if (p.starts_with("input.device[].")) {
      return "Per-device override for " + lowerFirst(std::string(label)) + ".";
    }
    return "Controls " + lowerFirst(std::string(label)) + ".";
  }

  std::string autoUnit(std::string_view path) {
    const std::size_t dot = path.rfind('.');
    const std::string_view leaf = dot == std::string_view::npos ? path : path.substr(dot + 1);
    if (leaf.ends_with("_ms")) {
      return "ms";
    }
    for (const std::string_view token :
         {"width", "height", "radius", "gap", "padding", "offset", "softness", "size", "stroke"}) {
      if (leaf.find(token) != std::string_view::npos) {
        return "px";
      }
    }
    return {};
  }

} // namespace

namespace schema_meta {

  const std::vector<Section>& appearanceSections() {
    static const std::vector<Section> kSections{
        Section{
            .id = "window-frame",
            .title = "Window frame",
            .paths = {
                "appearance.border_width",
                "appearance.outer_border_width",
                "appearance.corner_radius",
                "appearance.corner_shape",
                "appearance.drag_opacity",
                "appearance.opaque_fullscreen",
                "appearance.prefer_no_csd",
            },
        },
        Section{
            .id = "blur",
            .title = "Blur",
            .paths = {
                "appearance.blur.enabled",
                "appearance.blur.optimized",
                "appearance.blur.client_requests",
                "appearance.blur.passes",
                "appearance.blur.radius",
                "appearance.blur.noise",
                "appearance.blur.brightness",
                "appearance.blur.contrast",
                "appearance.blur.saturation",
            },
        },
        Section{
            .id = "shadow",
            .title = "Shadow",
            .paths = {
                "appearance.shadow.enabled",
                "appearance.shadow.softness",
                "appearance.shadow.offset_x",
                "appearance.shadow.offset_y",
            },
        },
        Section{
            .id = "title-bar",
            .title = "Title bar",
            .paths = {
                "appearance.title_bar.mode",
                "appearance.title_bar.height",
                "appearance.title_bar.font",
                "appearance.title_bar.title_align",
                "appearance.title_bar.button_position",
                "appearance.title_bar.buttons",
                "appearance.title_bar.button_size",
                "appearance.title_bar.button_gap",
                "appearance.title_bar.button_padding",
                "appearance.title_bar.button_corner_radius",
                "appearance.title_bar.button_glyph",
                "appearance.title_bar.button_glyph_size",
                "appearance.title_bar.button_glyph_stroke",
                "appearance.title_bar.button_background",
            },
        },
        Section{
            .id = "tab-bar",
            .title = "Tab bar",
            .paths = {
                "appearance.tab_bar.visible",
                "appearance.tab_bar.hide_when_single",
                "appearance.tab_bar.position",
                "appearance.tab_bar.attach",
                "appearance.tab_bar.height",
                "appearance.tab_bar.font",
                "appearance.tab_bar.title_format",
                "appearance.tab_bar.title_align",
                "appearance.tab_bar.padding",
                "appearance.tab_bar.tab_gap",
                "appearance.tab_bar.gap",
                "appearance.tab_bar.corner_radius",
                "appearance.tab_bar.max_tabs",
                "appearance.tab_bar.overflow",
            },
        },
    };
    return kSections;
  }

  const std::vector<Section>& inputSections() {
    static const std::vector<Section> kSections{
        Section{
            .id = "keyboard",
            .title = "Keyboard",
            .paths = {
                "input.keyboard.layout",
                "input.keyboard.variant",
                "input.keyboard.model",
                "input.keyboard.options",
                "input.keyboard.repeat_rate",
                "input.keyboard.repeat_delay",
                "input.keyboard.numlock_toggle",
                "input.keyboard.track_layout",
            },
        },
        Section{
            .id = "pointer-focus",
            .title = "Pointer & focus",
            .paths = {
                "input.focus.follows_mouse",
                "input.focus.follows_mouse_max_scroll",
                "input.focus.hover_raises",
                "input.focus.hover_raise_delay_ms",
                "input.focus.refocus_raises",
                "input.client_window_drag",
                "input.tiled_edge_resize",
                "input.x11_input_allow",
                "input.middle_click_paste",
                "input.mod_right_double_click",
                "input.window_drag_toggle",
            },
        },
        Section{
            .id = "mouse",
            .title = "Mouse",
            .paths = {
                "input.mouse.sensitivity",
                "input.mouse.accel_profile",
                "input.mouse.natural_scroll",
                "input.mouse.left_handed",
                "input.mouse.scroll_button",
                "input.mouse.scroll_button_lock",
                "input.mouse.scroll_factor",
            },
        },
        Section{
            .id = "touchpad",
            .title = "Touchpad",
            .paths = {
                "input.touchpad.enabled",
                "input.touchpad.tap",
                "input.touchpad.tap_and_drag",
                "input.touchpad.drag_lock",
                "input.touchpad.natural_scroll",
                "input.touchpad.left_handed",
                "input.touchpad.disable_while_typing",
                "input.touchpad.disable_on_external_mouse",
                "input.touchpad.accel_profile",
                "input.touchpad.sensitivity",
                "input.touchpad.scroll_factor",
                "input.touchpad.scroll_method",
                "input.touchpad.click_method",
                "input.touchpad.tap_button_map",
            },
        },
        Section{
            .id = "gestures",
            .title = "Touchpad gestures",
            .paths = {
                "input.touchpad.gestures.three_finger.up",
                "input.touchpad.gestures.three_finger.down",
                "input.touchpad.gestures.three_finger.left",
                "input.touchpad.gestures.three_finger.right",
                "input.touchpad.gestures.four_finger.up",
                "input.touchpad.gestures.four_finger.down",
                "input.touchpad.gestures.four_finger.left",
                "input.touchpad.gestures.four_finger.right",
            },
        },
        Section{
            .id = "tablet",
            .title = "Tablet",
            .paths = {
                "input.tablet.calibration_matrix",
                "input.tablet.enabled",
                "input.tablet.left_handed",
                "input.tablet.map_to_focused_output",
                "input.tablet.map_to_focused_window",
                "input.tablet.map_to_output",
            },
        },
        Section{
            .id = "touch",
            .title = "Touch",
            .paths = {
                "input.touch.enabled",
                "input.touch.map_to_output",
            },
        },
        Section{
            .id = "cursor-behavior",
            .title = "Cursor behavior",
            .paths = {
                "input.cursor.hardware_cursor",
                "input.cursor.follows_focus",
                "input.cursor.hide_when_typing",
                "input.cursor.hide_on_touch",
                "input.cursor.hide_timeout_ms",
                "input.cursor.warp_on_open",
            },
        },
        Section{
            .id = "drag-edge-scroll",
            .title = "Drag edge scroll",
            .paths = {
                "input.drag_edge_scroll.enabled",
                "input.drag_edge_scroll.trigger_zone",
                "input.drag_edge_scroll.delay_ms",
                "input.drag_edge_scroll.max_speed",
            },
        },
    };
    return kSections;
  }

  const std::vector<Section>& layoutSections() {
    static const std::vector<Section> kSections{
        Section{
            .id = "layout",
            .title = "Layout",
            .paths = {
                "layout.mode",
                "layout.gap",
                "layout.client_maximize",
                "layout.extent_presets",
                "layout.new_exits_fullscreen",
            },
        },
        Section{
            .id = "scrolling",
            .title = "Scrolling",
            .paths = {
                "layout.scrolling.center_underfull_strip",
                "layout.scrolling.center_focused",
                "layout.scrolling.center_on_overview_select",
                "layout.scrolling.default_extent_fraction",
                "layout.scrolling.scroll_step",
            },
        },
        Section{
            .id = "dwindle",
            .title = "Dwindle",
            .paths = {
                "layout.dwindle.preserve_split",
                "layout.dwindle.new_toward_cursor",
            },
        },
        Section{
            .id = "master",
            .title = "Master",
            .paths = {
                "layout.master.position",
                "layout.master.default_width_fraction",
                "layout.master.new_on_top",
                "layout.master.new_becomes_master",
            },
        },
        Section{
            .id = "stacking",
            .title = "Stacking",
            .paths = {
                "layout.stacking.drop_zones",
                "layout.stacking.drop_zone_actions.top",
                "layout.stacking.drop_zone_actions.bottom",
                "layout.stacking.drop_zone_actions.left",
                "layout.stacking.drop_zone_actions.right",
                "layout.stacking.drop_zone_actions.top_left",
                "layout.stacking.drop_zone_actions.top_right",
                "layout.stacking.drop_zone_actions.bottom_left",
                "layout.stacking.drop_zone_actions.bottom_right",
            },
        },
        Section{
            .id = "tabs",
            .title = "Tabs",
            .paths = {
                "layout.tabs.default_display",
                "layout.tabs.new_tab_position",
                "layout.tabs.wrap_focus",
                "layout.tabs.scroll_switches_tabs",
                "layout.tabs.middle_click_closes",
            },
        },
        Section{
            .id = "struts",
            .title = "Struts",
            .paths = {
                "layout.struts.left",
                "layout.struts.right",
                "layout.struts.top",
                "layout.struts.bottom",
            },
        },
        Section{
            .id = "workspaces",
            .title = "Workspaces",
            .paths = {
                "workspaces.back_and_forth",
                "workspaces.cross_output_switch",
                "workspaces.empty_above",
                "workspaces.skip_empty",
            },
        },
        Section{
            .id = "overview",
            .title = "Overview",
            .paths = {
                "overview.background_blur",
                "overview.close_buttons",
                "overview.right_button_pan",
                "overview.spread.all_outputs",
                "overview.spread.all_workspaces",
                "overview.spread.workspace_strip",
                "overview.titles",
                "overview.zoom",
                "overview.scroll_factor_horizontal",
                "overview.scroll_factor_vertical",
                "overview.shortcuts",
                "overview.shortcut_keys",
                "overview.workspace_wallpaper",
                "overview.switcher.style",
                "overview.switcher.show_app_icon",
                "overview.switcher.show_caption",
                "overview.switcher.show_count",
                "overview.switcher.colorize_icons",
                "overview.switcher.mru",
                "overview.switcher.current_workspace_only",
                "overview.switcher.show_all_outputs",
            },
        },
    };
    return kSections;
  }

  FieldMeta fieldMeta(std::string_view path) {
    const auto& appearance = appearanceMeta();
    if (const auto found = appearance.find(std::string(path)); found != appearance.end()) {
      return found->second;
    }
    const auto& input = inputMeta();
    if (const auto found = input.find(std::string(path)); found != input.end()) {
      return found->second;
    }
    const auto& layout = layoutMeta();
    if (const auto found = layout.find(std::string(path)); found != layout.end()) {
      return found->second;
    }
    const auto& hotCorners = hotCornerMeta();
    if (const auto found = hotCorners.find(std::string(path)); found != hotCorners.end()) {
      return found->second;
    }
    return autoMeta(path);
  }

  FieldMeta autoMeta(std::string_view path) {
    const std::size_t dot = path.rfind('.');
    const std::string_view leaf = dot == std::string_view::npos ? path : path.substr(dot + 1);
    std::string label = titleCase(leaf);
    std::string unit = autoUnit(path);
    if (label.ends_with(" Ms") && leaf.ends_with("_ms")) {
      label.erase(label.size() - 3);
      unit = "ms";
    } else if (label.ends_with(" Px") && leaf.ends_with("_px")) {
      label.erase(label.size() - 3);
      unit = "px";
    } else if (label.ends_with(" S") && leaf.ends_with("_s")) {
      label.erase(label.size() - 2);
      unit = "s";
    }
    if (path == "animation.windows_in.style") {
      label = "Opening style";
    } else if (path == "animation.windows_out.style") {
      label = "Closing style";
    } else if (path == "animation.workspaces.style") {
      label = "Transition style";
    } else if (path == "animation.overview.workspace_curve") {
      label = "Filmstrip curve";
    } else if (path == "animation.windows_drag.physics") {
      label = "Enable drag physics";
    }
    std::string description = autoDescription(path, label);
    return {
        .label = std::move(label),
        .unit = std::move(unit),
        .description = std::move(description),
    };
  }

  bool isEditableKind(schema::Kind kind) {
    switch (kind) {
    case schema::Kind::Bool:
    case schema::Kind::Int:
    case schema::Kind::Float:
    case schema::Kind::String:
    case schema::Kind::Enum:
      return true;
    default:
      return false;
    }
  }

  std::string_view ownerPage(std::string_view path) {
    if (path == "input.cursor.theme" || path == "input.cursor.size" || path == "effects.cursor") {
      return "Cursors";
    }
    if (path == "appearance" || path.starts_with("appearance.")) {
      return "Appearance";
    }
    if (path == "input" || path.starts_with("input.")) {
      return "Input";
    }
    if (path == "layout" || path.starts_with("layout.") || path == "workspaces"
        || path.starts_with("workspaces.") || path == "overview" || path.starts_with("overview.")
        || path == "workspace" || path.starts_with("workspace.") || path.starts_with("workspace[")) {
      return "Layout";
    }
    if (path == "output" || path.starts_with("output.")) {
      return "Displays";
    }
    if (path == "window_rule" || path.starts_with("window_rule.") || path.starts_with("window_rule[")) {
      return "Window Rules";
    }
    if (path == "hot_corners" || path.starts_with("hot_corners.")) {
      return "Hot Corners";
    }
    if (path == "general.autostart") {
      return "Autostart";
    }
    const std::string_view generalLeaf =
        path.starts_with("general.") ? path.substr(std::string_view("general.").size()) : path;
    for (const std::string_view key :
         {"mod_key", "xwayland", "xwayland_primary_output", "xwayland_native_resolution",
          "xwayland_xsettings", "nvidia_sync_workaround", "show_cheatsheet",
          "focus_on_activate", "attach_modal_dialogs", "honor_restored_maximize"}) {
      if (generalLeaf == key) {
        return "General";
      }
    }
    return {};
  }

  std::optional<std::string> readOnlyReason(std::string_view path, schema::Kind kind) {
    if (path == "colors" || path.starts_with("colors.")) {
      return "Theme-owned";
    }
    if (path == "include" || path.starts_with("include.") || path == "environment"
        || path.starts_with("environment.") || path == "drm" || path.starts_with("drm.")) {
      return "File/restart-managed";
    }
    if (path == "effects.cursor") {
      return "Owned by Cursors";
    }
    if (path == "effects" || path.starts_with("effects.")) {
      return "Preset/file-managed";
    }
    if (path == "window_rule" || path.starts_with("window_rule.") || path.starts_with("window_rule[")) {
      return "Window Rules page";
    }
    if (path.starts_with("layer_rule")
        || path.starts_with("scratchpad") || path.starts_with("security_context_rule")
        || path == "input.device" || path.starts_with("input.device.")
        || path.starts_with("input.device[") || path == "workspace"
        || path.starts_with("workspace.") || path.starts_with("workspace[")) {
      return "File-managed rule list";
    }
    if (path == "keybinds" || path.starts_with("keybinds.")
        || path == "global_shortcuts" || path.starts_with("global_shortcuts.")) {
      return "File-managed";
    }
    if (const std::string_view owner = ownerPage(path); !owner.empty()) {
      return "Owned by " + std::string(owner);
    }
    if (kind == schema::Kind::Table || kind == schema::Kind::Map
        || kind == schema::Kind::ArrayOfTables) {
      return "Container";
    }
    if (!isEditableKind(kind)) {
      return "Unsupported type";
    }
    return std::nullopt;
  }

  std::string_view sectionTitle(std::string_view section) {
    static const std::unordered_map<std::string, std::string_view> kTitles{
        {"animation", "Animations"},
        {"appearance", "Appearance"},
        {"colors", "Colors"},
        {"drm", "DRM"},
        {"effects", "Effects"},
        {"environment", "Environment"},
        {"events", "Events"},
        {"general", "General"},
        {"global_shortcuts", "Global shortcuts"},
        {"hot_corners", "Hot corners"},
        {"include", "Includes"},
        {"input", "Input"},
        {"keybinds", "Keybinds"},
        {"layer_rule", "Layer rules"},
        {"layout", "Layout"},
        {"output", "Outputs"},
        {"overview", "Overview"},
        {"scratchpad", "Scratchpads"},
        {"screencast", "Screencast"},
        {"security_context_rule", "Security context rules"},
        {"window_rule", "Window rules"},
        {"workspace", "Workspace rules"},
        {"workspaces", "Workspaces"},
    };
    if (const auto found = kTitles.find(std::string(section)); found != kTitles.end()) {
      return found->second;
    }
    static std::unordered_map<std::string, std::string> fallback;
    const auto [it, inserted] = fallback.try_emplace(std::string(section), titleCase(section));
    (void)inserted;
    return it->second;
  }

  std::string_view advancedTabId(std::string_view section) {
    if (section == "animation") {
      return "animation";
    }
    if (section == "effects" || section == "colors") {
      return "effects";
    }
    if (section == "window_rule" || section == "layer_rule" || section == "scratchpad"
        || section == "security_context_rule") {
      return "rules";
    }
    if (section == "drm" || section == "environment" || section == "include" || section == "events"
        || section == "screencast" || section == "global_shortcuts") {
      return "system";
    }
    return "other";
  }

  SchemaCounts schemaCounts(const schema::Catalog& catalog) {
    SchemaCounts counts;
    counts.totalOptions = catalog.options.size();
    std::set<std::string> sections;
    for (const schema::Option& option : catalog.options) {
      if (schema::isContainer(option.kind)) {
        ++counts.containers;
      } else if (schema::isPlaceholderPath(option.path)) {
        ++counts.fileManagedPaths;
      } else if (isEditableKind(option.kind) && !readOnlyReason(option.path, option.kind).has_value()) {
        ++counts.editableLeaves;
      } else {
        ++counts.readOnlyLeaves;
      }
      const std::size_t dot = option.path.find('.');
      std::string section(option.path.substr(0, dot));
      if (section.ends_with("[]")) {
        section.resize(section.size() - 2);
      }
      if (!section.empty()) {
        sections.insert(std::move(section));
      }
    }
    counts.sections = sections.size();
    return counts;
  }

  bool matchesAdvancedQuery(
      std::string_view query, std::string_view section, const schema::Option& option
  ) {
    if (query.empty()) {
      return true;
    }
    if (containsInsensitive(sectionTitle(section), query) || containsInsensitive(section, query)) {
      return true;
    }
    const FieldMeta meta = fieldMeta(option.path);
    return containsInsensitive(meta.label, query) || containsInsensitive(option.path, query)
        || containsInsensitive(meta.description, query);
  }

} // namespace schema_meta
