# Trial: native window management on macOS

**Commit:** `7d7e18a5f` (last code commit `349d1a935`). **Date:** 2026-12-16. **Machine:** macOS 27.3,
GTK 4.24.2. **Compared with:** the previous trial on `a419cab07` (2026-12-06, see the git history) and
the baseline in `baseline.md`.

**Result: faults in the window order.** A minimized dialog came back from the Dock when Siril lost focus.
The follow-up with real clicks found two more. All three are fixed, see *Follow-up* below. T1–T5, T8, T9,
T11 and the Fn keys are not run on the fixes.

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

## Follow-up with real clicks and keys, 2026-12-16

Run by Claude with full screen control, on `e6ff1b003` and then on the fixes below. TextEdit was the
other app. Fn keys cannot be sent this way, so Fill, Left and Return to Previous Size were chosen in the
Window menu. ⌘< gave no change on the dialog, as with synthetic keys before, so it is not checked.

| Case | Before the fixes | After the fixes |
|---|---|---|
| Minimized dialog, then switch app | **NO**: Statistics came back from the Dock | **yes**: it stays in the Dock |
| Hide Siril and show it again | yes | not run again |
| T18 Curves or Statistics, click in the image | yes | **yes**; Fill, Left, Return to Previous Size and ⌘M work on Curves |
| T20 two dialogs, switch app and back | – | **yes** |
| T7, T17 quit dialog, with Statistics open | **NO**: it opened behind Statistics, which it blocks | **yes**: in front at once, ⌘M does nothing, and it does not cover TextEdit |
| ⌘O with Statistics open | **NO**: Statistics covered the file list | **yes** |
| T16 Preferences, main window in full screen | – | **yes** |
| T16 Statistics, main window in full screen | – | **NO**: it opens as its own full-screen window |
| Quit dialog, main window in full screen | **NO**: its own full-screen window, black after Cancel | **NO**, unchanged |
| T10 test run | 28 OK | **28 OK, 0 failed** |

**Fixed in `macos_windows.c`**

1. Minimized windows are no longer ordered when Siril loses focus.
2. Modal dialogs get their level from this code. GTK attaches child windows again when a window becomes
   the main window (`_gdk_macos_display_surface_became_main`), and AppKit then gives them the level of
   the parent. Traced with `lldb`. The level is therefore set once more after that.
3. Child windows that are not modal, such as the file browser, get a level between the other dialogs and
   the modal ones. AppKit puts a child window last in its level, and `orderFront:` does not change it.

After the runs in the table, the review gave two small changes: a child of a modal window gets the level of
its parent, and the levels are also set again after a window comes back from the Dock. They are checked with
`lldb` (simulated) and the test run (28 OK), not with real clicks.

**Dialogs in full screen, not fixed in this round.** The quit dialog does the same in a build without
`siril_macos_setup_all_windows` and with `dialogs.c` from `origin/master`, so it does not come from this
branch. AppKit does it while GTK attaches the window, before this code sees it. Statistics was not tried
in that build.

**Fixed afterwards: dialogs in full screen, and closed dialogs that came back.** Checked with real clicks:

| Case | Result |
|---|---|
| T16 main window in full screen: quit dialog and Cancel, ⌘O, Statistics, Preferences | **yes**: all open on top of the main window, and nothing is black after Cancel |
| Leave full screen with Statistics open, then Statistics itself in and out of full screen | **yes** |
| T21 one closed, one minimized and one open dialog, switch app and back | **yes**. Before the fix, closed Preferences and Open Image came back on the screen when Siril lost focus |
| T22 ⌘Q and ⌘O with Statistics open | **yes** |
| T10 test run | **28 OK, 0 failed** |

- macOS opens a window marked `FullScreenPrimary` as its own full-screen window while the active window is in
  full screen. Dialogs are marked `FullScreenAuxiliary` as long as the main window is in full screen.
- GTK attaches a child window before `realize` reaches this code, so `addChildWindow:ordered:` is overridden in
  GTK's window class to mark the child first.
- The closed dialogs came back for the same reason as the minimized ones: `orderedWindows` includes them, and
  `orderWindow:` shows them.
- Statistics was opened through `lldb` in full screen, since Siril's toolbar is hidden there.
- `gdk_surface_thaw_updates: assertion` comes from GTK. The small GTK program gave it too, without Siril code.

**Manual check by the developer, 2026-12-16,** on Curves with the fixes above: Fn+Ctrl+F, Fn+Ctrl+← and → and ⌘<
work. Fn+Ctrl+↑ and ↓ do nothing. The developer accepts that. A likely reason is that Curves is too tall for half
the screen, but that is not checked. Fn+Ctrl+R was not mentioned.

**The `gdk_frame_timings_*` warnings** come from GTK's own frame clock and also without `lldb`. A small GTK
program without Siril code gave one of them, but not `throttling_hint`. They cannot be fixed in Siril.

**Seen and accepted:** while another app is active and a modal dialog is open, the other dialogs are
behind the main window. They are in front again when Siril is active. The developer has accepted that the
Python editor can be in front of the dialogs then. ⌘H is Siril's own shortcut for the histogram
(`callbacks.c:2080`), so it does not hide the app.

## For later
- The `gtk-interface-color-scheme` warning in `callbacks.c`: its own issue for Siril, not this branch.
- The pointer over the divider between the image and the side panel (from `learning.md`, its own issue).
- The other calls to `gtk_window_set_transient_for` outside `siril_open_dialog` still make child windows
  (slice 5).
- The start page shows commit `a420becf1` for a build of `7d7e18a5f`. The hash is set when the build
  folder is configured, so do not use it to tell which build is running.
- A dialog that is itself in full screen: another dialog opened from it may get its own full-screen window.
