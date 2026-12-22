# Trial: native window management on macOS

**Commit:** `3d78c7b72`. **Date:** 2026-12-22. **Machine:** macOS 27.3, GTK 4.24.2. **Compared with:** the
trial on `4c809a5ec` (git history of this file). No new build of `origin/master` was made, so the new
findings are not compared with it.

**Result: the three faults from the last trial are fixed, and two new ones were found.** In full screen, the
quit dialog opens as a full-screen window of its own when a dialog, not the main window, is active. And ⌘Q
brings some minimized windows back from the Dock. `macos-build` is unsettled: GitHub had no macOS runner.
⌘< and the Fn keys were not run. The other cases pass.

Test data: one made-up FITS image, 900 × 600 pixels with 150 random stars, and a TextEdit window with a
made-up word. Output and logs are outside the repository.

## How it was run

Claude ran a separate app bundle for the same binary (`org.siril.Siril.trial`), with its own copy of the
configuration, and drove it with full screen control: real clicks, real ⌘ keys and the Window menu. TextEdit
was the other app. Siril was started twice. Fill, Center, Left, Right and Return to Previous Size were chosen
in the Window menu, since Fn keys and ⌘< cannot be sent this way. `lldb` was used to open `nina_light_curve`,
which needs a plate-solved sequence, and to read the window state for fault 2.

## Results

| Case | Previous trial (`4c809a5ec`) | Now (`3d78c7b72`) | How |
|---|---|---|---|
| T10/T13 test run | 28 OK, 0 failed | **28 OK, 0 failed** | local build, outside the sandbox |
| T14/K10 `macos-build` | green | **unsettled**: "not acquired by Runner", no step ran | GitHub Actions |
| `ci` (Linux without GUI) | green | **green on `3d78c7b72`** | GitHub Actions |
| T15/K11 `#ifdef OS_OSX` | OK, agreed exceptions | **OK, same exceptions**: the five changed upstream files are identical after `unifdef -UOS_OSX` | `unifdef` |
| T1 main window: K1, K2, K3, Fill, Center, Left, Return, ⌘M, full screen (menu) | yes | **yes** | real clicks |
| T2 Statistics: K1, K2, K3, Fill, Left, Return, click in the image | yes | **yes** | real clicks |
| K8 ⌘W | yes | **yes**: closes the image in the main window, nothing happens in Statistics | real keys |
| T3 Python editor: K1, K3, Fill, Right, Return, ⌘M | yes | **yes** | real clicks |
| T4 plot window (`profile`): K1, K3, Fill, Left, ⌘M | yes | **yes** | real clicks |
| T5 ⌘< around three windows | not run | **not run**. The developer passed it on `4c809a5ec`, and `OS_utils.c` is unchanged since | – |
| Fn keys (K4, K7) | not run | **not run**, same as T5 | – |
| T6 Preferences, fixed size | yes | **yes**: Fill, Zoom and Full Screen grey, the green button does nothing | real clicks |
| T7 ⌘M on the quit dialog | yes | **yes** | real keys |
| **T8 popup menus** | partly | **yes**: Tools and Image Processing open on top of Statistics, an item can be chosen there, Fill with a menu open works, a click outside closes it | real clicks |
| T9 | no, Siril's own code | dropped from this branch 2026-12-20 | – |
| K9/T11 ⌘O, ⌘F, and ⌘Z, ⌘Y in the editor | yes | **yes** | real keys |
| T12 the editor's menu bar | yes | **yes** | screenshot |
| **T16 dialogs over full screen** | partly | **partly**: Statistics and Preferences, shown on the desktop before or minimized, open on top. So do ⌘O and the quit dialog from the main window. **NO**: the quit dialog when Statistics is active (fault 1) | real clicks |
| T17 quit dialog and another app | yes | **yes**: stays behind TextEdit | real clicks |
| T18 Curves and Statistics, click in the image | yes | **yes** | real clicks |
| T19 Aberration Inspector, light curve: ⌘M | yes | **yes**: only the dialog is minimized. See fault 2 for the light curve and ⌘Q | real keys, `lldb` |
| **Minimized inspector, image redraws, Curves opens** | no | **yes**: it stays in the Dock, the menu brings it back, and its panels follow the image | real clicks |
| T20 two dialogs, switch app and back | yes | **yes**, also in full screen with the quit dialog open | real clicks |
| T21 closed, minimized and open dialogs, switch app | yes | **yes** | real clicks |
| T22 ⌘Q and ⌘O with Statistics open | yes | **yes** | real keys |

## What the trial found

**Fault 1 (T16): in full screen, the quit dialog fills the screen when a dialog is active.**

- Steps: main window in full screen, open Statistics with ⌥S, press ⌘Q without clicking the main window.
  Expected: the quit dialog opens on top. Result: it opens as a full-screen window of its own. Cancel goes
  back, and Statistics is still there.
- Seen 2 of 2. Control: after a click in the main window, the quit dialog and the question about unsaved
  script changes open on top, once each.
- Cause, read in the code: the parent of the dialog is the active window (`siril_get_active_window`), here
  Statistics. `add_child_window` (`macos_windows.c`) only changes the child when the parent itself is in full
  screen, and Statistics is not. Other questions that use the active window as parent
  (`message_dialog.c`) should do the same, but were not tried.
- The condition is the same in `4c809a5ec`, so it is not from the last bug slice. The earlier trials clicked
  the main window first.

**Fault 2: ⌘Q brings some minimized windows back from the Dock.**

- Steps: open the script editor, minimize it with ⌘M, click the main window, press ⌘Q. Expected: the editor
  stays in the Dock. Result: it is restored behind the quit dialog. Seen 1 of 1 with real clicks. The same
  with `nina_light_curve`, 4 of 4, but that dialog was opened through `lldb`.
- Control: Preferences, Aberration Inspector and Curves stay in the Dock.
- Measured: the quit dialog's parent is the minimized light-curve window, and AppKit shows a parent when it
  gets a child. GTK also still counts the minimized Preferences and Aberration Inspector as active, together
  with the main window.
- Likely cause, not traced: `siril_get_active_window` (`callbacks.c:1688`) returns the first window that counts
  as active, and windows made in code after the main window come first in GTK's list.
- Not compared with `origin/master`. The editor could be minimized there with the yellow button, so for the
  editor it may be older than the branch.

**For a person to judge**

- In full screen, ⌥S when Statistics is already open on the desktop: macOS switches to the desktop, TextEdit
  becomes the active app, and Statistics is behind it. 2 of 2. It was decided 2026-12-20 that open dialogs may
  stay on the desktop, but not what should happen when the user asks for one.
- With the quit dialog open and another app active, Statistics and Curves are hidden behind Siril's main
  window. They are in front again when Siril is active.
- With unsaved text in the editor, Cancel on ⌘Q in full screen shows the editor in a full-screen window of its
  own. It is Siril's code that opens the editor there, and separate windows may do that.
- Warnings: `gdk_surface_thaw_updates` came 9 and 5 times and `gdk_frame_timings_*` 5 and 6 times in the two
  runs, and `Window move completed without beginning` once in each. All are known. New:
  `gdk_surface_request_layout: assertion 'frame_clock' failed`, twice in the second run, at the times when
  the full-screen quit dialog of fault 1 was cancelled.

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
