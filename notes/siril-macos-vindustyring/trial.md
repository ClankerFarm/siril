# Trial: native window management on macOS

**Commit:** `f6f59e458`. **Date:** 2026-12-22. **Machine:** macOS 27.3, GTK 4.24.2. **Compared with:** the
trial on `3d78c7b72` (git history of this file). No new build of `origin/master` was made.

**Result: both faults from the last trial are fixed, and no new faults in this branch were found.**
`macos-build` got no runner on this commit, but is green on `572c09f1b`, where only notes differ. ⌘< and the
Fn keys were not run in the trial, since they cannot be sent this way. The developer passed them in the manual
check. Every other case passes.

Test data: one made-up FITS image, 900 × 600 pixels with 150 random stars, a made-up line in the script
editor, and a TextEdit window with a made-up word. Output and logs are outside the repository.

## How it was run

As the last trial: a separate app bundle for the same binary, with its own copy of the configuration, driven
with real clicks, real ⌘ keys and the Window menu. TextEdit was the other app. Siril was started twice. Before
the second start, the divider position in the copied configuration was set back, because the side panel had no
width (see *For later*). `lldb` was used only to open `nina_light_curve`, which needs a plate-solved sequence.

## Results

| Case | Previous trial (`3d78c7b72`) | Now (`f6f59e458`) | How |
|---|---|---|---|
| T10/T13 test run | 28 OK, 0 failed | **28 OK, 0 failed** | local build, outside the sandbox |
| T14/K10 `macos-build` | unsettled | **green on `572c09f1b`** (28 OK, 0 failed), where only notes differ. On `f6f59e458` and `ff19ea236`: "not acquired by Runner", no step ran | GitHub Actions |
| `ci` (Linux without GUI) | green | **green** | GitHub Actions |
| T15/K11 `#ifdef OS_OSX` | OK, agreed exceptions | **OK, same exceptions**: the six changed upstream C files are identical after `unifdef -UOS_OSX` | `unifdef` |
| T1 main window: K1, K2, K3, Fill, Center, Left, Return, ⌘M, full screen (menu) | yes | **yes** | real clicks |
| T2 Statistics: K1, K2, K3, Fill, Return, click in the image | yes | **yes** | real clicks |
| K8 ⌘W | yes | **yes**: closes the image in the main window, nothing happens in Statistics | real keys |
| T3 Python editor: K1, K3, Fill, Right, Return, ⌘M | yes | **yes** | real clicks |
| T4 plot window (`profile`): K1, K3, Fill, Left, Return, ⌘M | yes | **yes** | real clicks |
| T5 ⌘< around three windows | not run | **not run**. The developer passed it on `4c809a5ec`, and `OS_utils.c` is unchanged since | – |
| Fn keys (K4, K7) | not run | **not run**, same as T5 | – |
| T6 Preferences, fixed size | yes | **yes**: Fill, Zoom and Full Screen grey, the green button does nothing | real clicks |
| T7 ⌘M on the quit dialog | yes | **yes** | real keys |
| T8 popup menus | yes | **yes**: Image Processing and Tools open on top of Statistics, items can be chosen, Fill with a menu open works, a click outside closes it | real clicks |
| T9 | dropped | dropped from this branch 2026-12-20 | – |
| K9/T11 ⌘O, ⌘F, and ⌘Z, ⌘Y in the editor | yes | **yes** | real keys |
| T12 the editor's menu bar | yes | **yes** | screenshot |
| **T16 dialogs over full screen** | partly (fault 1) | **yes**: Statistics (closed on the desktop first), Preferences, ⌘O and the quit dialog open on top, and macOS does not switch Space | real clicks |
| T17 quit dialog and another app | yes | **yes**: stays behind TextEdit | real keys |
| T18 Curves and Statistics, click in the image | yes | **yes**: both stay in front | real clicks |
| T19 Aberration Inspector, light curve: ⌘M | yes | **yes**: only the dialog is minimized | real keys, `lldb` |
| Minimized inspector, Curves opens and redraws the image | yes | **yes**: it stays in the Dock | real clicks |
| T20 two dialogs, switch app and back | yes | **yes**, also in full screen with the quit dialog open | real keys |
| T21 closed, minimized and open dialogs, switch app | yes | **yes** | real keys |
| T22 ⌘Q and ⌘O with Statistics open | yes | **yes** | real keys |

Each case once. Not repeated from the last trial: a dialog minimized on the desktop and restored in full
screen, and the inspector's panels following the image.

### The two faults, and the cases the bug slice left open

| ⌘Q or another question, with | Result |
|---|---|
| **Fault 1:** main window in full screen, Statistics active | **fixed**: on top, 1 of 1, and once more for the question about unsaved script changes |
| Full screen, Statistics left open on the desktop, main window active | on top of the full-screen window, no Space switch |
| The same, but the user is on the desktop with Statistics active | on top of Statistics on the desktop, no Space switch |
| Full screen, right after Preferences was closed | on top |
| **Fault 2:** script editor minimized, main window active | **fixed**: the editor stays in the Dock, through both questions and Cancel |
| Inspector, light curve and editor minimized at the same time | all three stay in the Dock |
| Plot window minimized | not brought back |
| Every window minimized | only the main window comes back, with the question on top |
| Another question ("Precision loss", 32 to 16 bits), editor minimized | on the main window, the editor stays in the Dock |

## Manual check, 2026-12-22

The developer ran these on the same build, and all work: T5 (⌘< around three windows), the Fn keys (Fn+Ctrl+F,
C, arrow and R, and Fn+F), ⌘Q in full screen with Statistics active, and ⌘Q with the script editor minimized.
The developer accepted the three points to judge below as they are.

## What the trial found

No new faults in this branch.

**For a person to judge** (same as in the last trial; accepted by the developer 2026-12-22)

- In full screen, ⌥S when Statistics is already open on the desktop: macOS switches to the desktop, TextEdit
  becomes the active app, and Statistics is behind it. It was decided 2026-12-20 that open dialogs may stay on
  the desktop, but not what should happen when the user asks for one.
- With the quit dialog open and another app active, Statistics and Curves are hidden behind Siril's main
  window. They are in front again when Siril is active.
- With unsaved text in the editor, Cancel on ⌘Q in full screen shows the editor in a full-screen window of its
  own. Not repeated now. It is Siril's code that opens the editor there.

**Warnings:** `gdk_surface_thaw_updates` came 9 and 0 times and `gdk_frame_timings_*` 2 and 1 times in the two
runs. Both are known. `gdk_surface_request_layout` from the last trial did not come back.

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
  uses that click to close the menu (`siril_macos_fix_popover_autohide`, the same in `origin/master`).
- Esc does not close the quit dialog. `message_dialog.c` has no handling of it, and is unchanged on this branch.
