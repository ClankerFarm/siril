# Trial: native window management on macOS

**Commit:** `190b54b70`. **Date:** 2026-12-22. **Machine:** macOS 27.3, GTK 4.24.2. **Compared with:** the
trial on `f6f59e458` (git history of this file), and a build of `1d107725c` for T23.

**Result: the native file panel now opens in front of the dialogs (T23), and no faults are left open.**
The trial started on `37e450230` and found that its fix hid the question about replacing a file. That was fixed
in `190b54b70`, and every result below is from that build unless it says otherwise.

**Scope:** the only code changed since `f6f59e458` is the window level of sheets in `macos_windows.c` (24 lines
added, 1 changed). T23 and the cases about window order were run. The cases marked "not repeated" were not, and
rest on the trial and the manual check on `f6f59e458`.

Test data: one made-up FITS image, 900 × 600 pixels with 150 random stars, a one-line script, and a TextEdit
note with one word. Output and logs are outside the repository.

## How it was run

A separate app bundle for the same binary, with its own copy of the configuration, driven with real clicks,
real ⌘ keys and the Window menu. TextEdit was the other app. The window order was also read from macOS
(`CGWindowListCopyWindowInfo`), front to back with levels, not only from screenshots.

## T23: the native file panel

| Case | `1d107725c` | `37e450230` | `190b54b70` |
|---|---|---|---|
| Open in the script editor, Statistics in the middle | **fault**: Statistics covers the panel | in front | not repeated |
| Save As, the same | not run | in front | **in front** |
| Save As with a name that exists: the question about replacing | not run | **fault**: hidden behind the panel, which does not respond | **in front**; Cancel goes back to the panel, and the file is unchanged |
| To TextEdit and back with Open (`37e450230`) or the question (`190b54b70`) open | not run | right | **right**: under TextEdit, and in front again afterwards |
| Path button in Preferences, also to TextEdit and back | not run | not run | **right** |
| The same with the main window in full screen | not run | not run | **right**, on top and in the same Space |
| Save As with the editor on the desktop and the main window in full screen | not run | not run | **in front**; macOS switches to the main window, and back to the editor after Save |
| Save to a new name | not run | not run | **the file is written** |

## Other results

| Case | Now (`190b54b70`) | How |
|---|---|---|
| T10/T13 test run | **28 OK, 0 failed** | local build, outside the sandbox |
| T14/K10 `macos-build`, and `ci` | **green on `37e450230`**. Not yet run on `190b54b70` | GitHub Actions |
| T15/K11 `#ifdef OS_OSX` | **OK, same exceptions** | `unifdef`, on `37e450230`; the file changed since is all macOS code |
| T1 main window: full screen on and off, K3 | **yes** | real clicks |
| T2 Statistics: Fill, K3 | **yes** | Window menu |
| T6 Preferences: Fill, Zoom and Full Screen grey | **yes** | Window menu |
| T7 ⌘M on the quit dialog | **yes** | real keys |
| T8 popup menus on top of Statistics, close on a click outside | **yes** | real clicks |
| K8 ⌘W closes the image | **yes** | real keys |
| T16 Statistics, Preferences, ⌘O and the quit dialog over full screen | **yes** | real keys |
| T17 quit dialog and another app | **yes** | real keys, window list |
| T18 Statistics, click in the main window | **yes** | real clicks |
| T19 inspector: ⌘M | **yes**: only the inspector is minimized. The light curve was not repeated | real keys |
| T20 switch app and back | **yes**, with Statistics, and with Preferences and Statistics | window list |
| T21 minimized editor and inspector, closed Preferences | **yes**: none comes back | window list |
| T22 ⌘Q and ⌘O with Statistics open | **yes** | real keys |
| T3, T4, T5, T11, T12, Fn keys (K4, K7), tiling | not repeated | – |
| T9 | dropped from this branch 2026-12-20 | – |

## What the trial found

- **Fixed:** the question from a file panel is a sheet on the panel, not on the Siril window, and stayed at
  level 0 behind the raised panel (`190b54b70`).
- **For a person to judge:** while another app is active, Statistics is in front of an open file panel, though
  both are behind that app. The panel is in front again when Siril is active. It is the same behaviour that was
  accepted for the quit dialog on 2026-12-22.

**Warnings:** `gdk_surface_thaw_updates` 6 times and `gdk_frame_timings_*` 4 times, both known. "Trying to
snapshot GtkGizmo without a current allocation" came once; the build of `1d107725c` gave it too.

## For later
- The `gtk-interface-color-scheme` warning in `callbacks.c`: its own issue for Siril, not this branch.
- The pointer over the divider between the image and the side panel (from `learning.md`, its own issue).
- The other calls to `gtk_window_set_transient_for` outside `siril_open_dialog` still make child windows
  (slice 5).
- The start page shows the commit from when the build folder was configured (`a420becf1`), not the build.
- A dialog that is itself in full screen: another dialog opened from it may get its own full-screen window.
- T9: ⌘F and macOS full screen do not know of each other (`siril_actions.c:186`). Siril's own code.
- After quitting in full screen, the side panel is hidden at the next start: Siril saves the divider's position
  from the wide window (`callbacks.c`, `pan_position`). Siril's own code. The narrow panel after ⌘F in the last
  trial may be the same.
- The side panel can end up with no width after the main window has been in full screen, and in this trial the
  divider could not be dragged out again (tried twice). Setting `pan_position` back in the configuration file
  fixed it at the next start. Probably the same cause as the point above, not traced.
- The first click on a question that opens from a popup menu, such as the bit depth menu, does nothing: Siril
  uses that click to close the menu. The cause is not traced. `siril_macos_fix_popover_autohide`, named here
  before, returns early with GTK 4.24.2, whose content view is `GtkMacosContentView`.
- Esc does not close the quit dialog. `message_dialog.c` has no handling of it, and is unchanged on this branch.
