# Trial: native window management on macOS

**Commit:** `7d7e18a5f` (last code commit `349d1a935`). **Date:** 2026-12-16. **Machine:** macOS 27.3,
GTK 4.24.2. **Compared with:** the previous trial on `a419cab07` (2026-12-06, see the git history) and
the baseline in `baseline.md`.

**Result: one fault in the code.** A minimized dialog comes back from the Dock when Siril loses focus.
The cases that need real keys and clicks are not run yet, so the trial is not complete.

Test data: one made-up FITS image, 900 × 600 pixels with 150 random stars, and a made-up plot with three
points. Output and logs are outside the repository.

## How it was run

Siril-dev ran in the background. `lldb` opened the windows and read level, parent, style and order from
`[NSApp orderedWindows]`. "Simulated" means that `update_all_window_levels(1)` or `(0)` was called in
place of switching to or from Siril. Nothing in this trial used a real key or a real click.

## Results

| Case | Previous trial (`a419cab07`) | Now (`7d7e18a5f`) | How |
|---|---|---|---|
| T10/T13 test run | 28 OK, 0 failed | **28 OK, 0 failed** | local build |
| T14/K10 `macos-build` | green | **green on `7d7e18a5f`**: 28 OK, 0 failed, 8 min | GitHub Actions |
| `ci` (Linux without GUI) | green | **green** | GitHub Actions |
| T15/K11 `#ifdef OS_OSX` | OK with agreed exceptions | **OK, same exceptions** | `unifdef` of `origin/master` and HEAD |
| K3 menu items and window list | yes | **yes**: all items, and all eight open windows are in the list | menu read |
| K5 Minimize on a dialog | yes | **yes**: only Statistics is minimized | `lldb` |
| **A minimized dialog stays in the Dock** | not a case; the code was not there | **NO**: it comes back when Siril loses focus | `lldb`, 3 of 3 |
| T3 Python editor, T4 plot window | yes (developer) | **partly**: not raised (level 0), can be minimized and go to full screen. Keys not run | `lldb` |
| T6 fixed-size dialogs | yes | **partly**: Preferences, Aberration Inspector and Automated light curve are kept out of full screen. Keys not run | `lldb` |
| T7 quit dialog | yes (developer) | **partly**: Minimize does nothing, and the dialog stays in front of the main window. ⌘M not run | `lldb` |
| T12 the editor's own menu bar | yes (developer) | **yes**: File, Edit, Script, Preferences, Help | screenshot |
| T18 dialog stays in front | – | **partly**: Curves and Statistics stay in front when the main window is ordered front. Real click and keys not run | `lldb`, simulated |
| T19 `edge_dialog`, `nina_light_curve` | – | **yes** for Minimize: no parent, and only the dialog is minimized. ⌘M not run | `lldb` |
| T20 switch away and back | – | **partly**: the dialogs go to level 0 and back to 3, in front of the main window. Another app's window not checked | `lldb`, simulated |
| T1, T2, T5, T8, T9, T11, T16, T17, K2, K4, K6–K8 | yes (developer), T16 and T17 on `2220db62e` | **not run**: they need the developer with Siril in front | – |

## What the trial found

**Fault: a minimized dialog comes back from the Dock when Siril loses focus.**

- Steps: open Statistics, minimize it, switch to another app. Expected: it stays in the Dock. Result: it
  is restored, in front of the main window.
- Seen 2 of 2 times with `update_all_window_levels(0)`, and once with a posted
  `NSApplicationDidResignActiveNotification`. It has not been tried with a real switch of app.
- Control: the dialog stayed minimized when nothing was called, and when only the levels were raised.
- Cause: `update_all_window_levels` in `macos_windows.c` calls `orderWindow:relativeTo:` on every dialog,
  and `orderedWindows` includes minimized windows. Calling only `orderWindow:relativeTo:` on a minimized
  Statistics restored it.
- It came with `349d1a935`. Neither `a419cab07`, `2220db62e` nor `origin/master` has the call.

**For a person to judge**

- With a dialog and the Python editor open, switching away puts the dialogs just above the main window,
  so the editor ends up in front of them, the quit dialog included. They are in front again when Siril
  becomes active.
- `Gdk-WARNING: gdk_frame_timings_throttling_hint: runtime check failed` came three times in one run. It
  did not come in the run before. `lldb` paused Siril many times in both, so the cause is unsettled.
- The other warnings are the known ones from *Trial setup* in `plan.md`.

## For later

- The `gtk-interface-color-scheme` warning in `callbacks.c`: its own issue for Siril, not this branch.
- The pointer over the divider between the image and the side panel (from `learning.md`, its own issue).
- The other calls to `gtk_window_set_transient_for` outside `siril_open_dialog` still make child windows
  (slice 5).
- The start page shows commit `a420becf1` for a build of `7d7e18a5f`. The hash is set when the build
  folder is configured, so do not use it to tell which build is running.
