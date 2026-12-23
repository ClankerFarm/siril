# Trial: native window management on macOS

**Commit:** `fae5d59ae`. **Date:** 2026-12-23. **Machine:** macOS 27.3, GTK 4.24.2. **Compared with:** the
trial on `190b54b70` (git history of this file), a build of `b6d437af1` (before the fixes from the bug hunt) and
a build of `origin/master`, where the table or the text says so.

**Result: T7 and T24 to T29 pass with real clicks, and no new fault from this branch was found.** One fault was
found that Siril's `master` has too: the keyboard is dead after a switch of application with a menu open.

**Scope:** the code changed since `190b54b70` is the fixes for minimized windows, popups and modal windows
(seven files in `src/`). The new cases and the cases about window order were run. The cases marked "not
repeated" were not, and rest on earlier trials and the manual check on `f6f59e458`.

Test data: made-up FITS images, 900 × 600 pixels with 150 random stars, one of them in colour with made-up
coordinates, a sequence of six of them, an empty script, and a TextEdit note with one word. Output and logs are
outside the repository.

## How it was run

A separate app bundle for the same binary, with its own copy of the configuration, driven with real clicks,
real ⌘ keys and the Window menu. TextEdit was the other app. The window order was also read from macOS
(`CGWindowListCopyWindowInfo`), front to back with levels, not only from screenshots.

## The new cases

| Case | Result |
|---|---|
| T24 Statistics and Preferences open, main window minimized, to TextEdit and back | **yes**: both under TextEdit, then in front in the same order. The main window and a minimized star list stay in the Dock |
| T25 chosen again while minimized: Curves with a curve, histogram with a midtones value, profile with a title, plate solver with a focal length | **yes**: each came back with what was entered |
| T25 RGB composition and star recomposition with a changed setting | **yes**: no question about closing the image, setting kept |
| T25 colour calibration, photometric and spectrophotometric calibration with a changed setting | **yes** |
| T25 frame list with frame 3 selected | **yes** |
| T26 `lo` in the command line, to TextEdit and back | **yes**: the list goes under TextEdit and is on top again afterwards |
| T26 the same with the Image Processing menu open | **yes** for the order. On `b6d437af1` the note was hidden behind Siril. See the keyboard fault below |
| T27 ⌘Q, then the yellow button on the main window | **yes**: stays in the Dock, and comes back with the question in front |
| T28 Statistics open, main window minimized, Statistics closed | **yes**: the main window stays in the Dock |
| T28 star list minimized, two stars clicked | **yes**: the star is selected, the list stays in the Dock |
| T29 ⌘O with Statistics open, Maximize and Restore from the title bar menu | **yes**: level 4 over 3 all the way, also after TextEdit and back |

## Other results

| Case | Now (`fae5d59ae`) | How |
|---|---|---|
| T10/T13 test run | **28 OK, 0 failed** | local build, outside the sandbox |
| T14/K10 `macos-build`, and `ci` | **green on `f01255778`** (28 OK, 0 failed), which has the same code as `fae5d59ae`; only notes differ | GitHub Actions |
| T15/K11 `#ifdef OS_OSX` | **OK** for all ten changed upstream files, same exceptions | `unifdef` |
| T1 main window: full screen on and off, K3 | **yes** | Window menu |
| T2 Statistics: Fill, ⌘M | **yes** | Window menu, real keys |
| T3 script editor: ⌘M, window list | **yes** | real keys |
| T6 Preferences: Fill, Zoom and Full Screen grey | **yes** | Window menu |
| T7 ⌘M on the quit question | **yes**: nothing happens | real keys |
| T8 popup menus on top of Statistics | **yes** | real clicks |
| T12 the script editor has its own menu bar | **yes** | real clicks |
| T16 Preferences, ⌘O, the quit question and the command list over full screen | **yes** | real keys |
| T17, T20 quit question and Preferences, to another app | **yes** | real keys |
| T18 Preferences and Statistics, click in the main window | **yes** | real clicks |
| T21 minimized windows and closed dialogs, after switching apps | **yes**: none comes back | window list |
| T22 ⌘Q with Preferences and Statistics open, ⌘O with Statistics open | **yes** | real keys |
| T23 Open in the script editor with Statistics open, also to TextEdit and back | **yes** | window list |
| T23 Save As, and the question about replacing a file | **yes**: in front, Cancel goes back to the panel, the file is unchanged | window list |
| T23 the replace question to TextEdit and back, the path button in Preferences, and in full screen | not repeated | – |
| T4, T5, T11, T19, K8, Fn keys (K4, K7), tiling | not repeated | – |
| T9 | dropped from this branch 2026-12-20 | – |

New: with a save panel open, ⌘M minimizes the main window with the panel on it, and both come back in order.
The Window menu has single separators.

## What the trial found

- **Fault, not from this branch:** open a menu such as Image Processing, press ⌘Tab to another app and ⌘Tab
  back. The menu is still open, but no window has the keyboard: Esc, ⌘Q and ⌘M do nothing until the user clicks
  outside the menu, which puts everything right. If the user clicks the yellow button instead, the main window
  is minimized and the menu is left hanging on the screen. The same steps give the same result on
  `origin/master` and on `b6d437af1`. Not traced further. For a person to judge: a slice here, or its own issue.
- **For a person to judge:** a click in a window that is not active only makes it active, so its yellow button
  or its Close needs a second click. Seen on the main window on `origin/master` too. In other Mac apps the
  yellow button works on the first click.
- **For a person to judge, as accepted on 2026-12-22:** while another app is active, Statistics is in front of an
  open file panel or file window, though both are behind that app.

**Warnings:** `gdk_surface_thaw_updates` 21 times and `gdk_frame_timings_*` 7 times, both known. "GtkText - did
not receive a focus-out event" came twice in full screen, and on `origin/master` too. **Unsettled:**
`gdk_macos_monitor_get_workarea` failed an assertion twice as the main window left full screen. Nothing was
wrong on the screen. One run of full screen on and off on `origin/master` did not give it, but without the
dialogs that were open here.

## For later
- RGB composition and star recomposition open also when the user answers Cancel to "Close current image?". The
  image stays open. Siril's own code (`rgb_compositing_activate`, `star_remix_activate`).
- The profile button stays pressed after a click on Close in the dialog. `on_cut_close_button_clicked` looks for
  the action in the dialog, but it belongs to the main window. Siril's own code (`cut.c`, unchanged here).
- The `gtk-interface-color-scheme` warning in `callbacks.c`: its own issue for Siril, not this branch.
- The pointer over the divider between the image and the side panel (from `learning.md`, its own issue).
- The other calls to `gtk_window_set_transient_for` outside `siril_open_dialog` still make child windows
  (slice 5).
- The start page shows the commit from when the build folder was configured (`a420becf1`), not the build.
- A dialog that is itself in full screen: another dialog opened from it may get its own full-screen window.
- T9: ⌘F and macOS full screen do not know of each other (`siril_actions.c`). Siril's own code.
- After quitting in full screen, the side panel is hidden at the next start: Siril saves the divider's position
  from the wide window (`callbacks.c`, `pan_position`). Siril's own code. The build of `origin/master` did it
  too when it was stopped in full screen.
- The side panel can end up with no width after the main window has been in full screen. Probably the same
  cause as the point above, not traced.
- The first click on a question that opens from a popup menu does nothing: Siril uses that click to close the
  menu. The cause is not traced.
- Esc does not close the quit dialog. `message_dialog.c` has no handling of it, and is unchanged on this branch.
