# Trial: native window management on macOS

**Commit:** `4c809a5ec` (last code commit `15f922daa`). **Date:** 2026-12-16 and 17. **Machine:** macOS 27.3,
GTK 4.24.2. **Compared with:** the trial on `7d7e18a5f` and its follow-up (git history of this file), and a
build of unchanged `origin/master` (`3c350d61a`) run the same way for the new findings.

**Result: two faults that the branch brings in, and one case that is still not met.** Popup menus in the
main window open behind a raised dialog. A minimized dialog comes back from the Dock when Siril hides
another minimized dialog. A dialog that has been shown on the desktop opens on the desktop again when the
main window is in full screen, and macOS switches Space. The other cases pass, with real clicks and keys.

Test data: one made-up FITS image, 900 × 600 pixels with 150 random stars, and a made-up text in TextEdit.
Output and logs are outside the repository.

## How it was run

Claude ran a separate app bundle for the same binary (`org.siril.Siril.trial`), with its own copy of the
configuration, and drove it with full screen control: real clicks, real ⌘ keys and the Window menu.
TextEdit was the other app. Fn keys and ⌘< cannot be sent this way, so Fill, Center, Left and Return to
Previous Size were chosen in the Window menu, and ⌘< is left to the developer. `lldb` was only used to read
the window list and to open `nina_light_curve`, which needs a plate-solved sequence. The baseline build was
`origin/master` with `-DlibXISF=false`, started the same way.

## Results

| Case | Previous trial (`7d7e18a5f` + follow-up) | Now (`4c809a5ec`) | How |
|---|---|---|---|
| T10/T13 test run | 28 OK, 0 failed | **28 OK, 0 failed** | local build, outside the sandbox |
| T14/K10 `macos-build` | green | **green on `4c809a5ec`** | GitHub Actions |
| `ci` (Linux without GUI) | green | **green on `4c809a5ec`** | GitHub Actions |
| T15/K11 `#ifdef OS_OSX` | OK, agreed exceptions | **OK, same exceptions**: the four upstream files are identical after `unifdef -UOS_OSX` | `unifdef` |
| T1 main window: K1, K2, K3, Fill, Center, Left, Return, ⌘M, Fn+F (menu) | partly | **yes** | real clicks |
| T2 Statistics: K1, Fill, Left, Return, click in the image | yes | **yes** | real clicks |
| K8 ⌘W | – | **yes**: closes the image in the main window, nothing happens in Statistics | real keys |
| T3 Python editor: K1, K3, Fill, Right, ⌘M | partly | **yes** | real clicks |
| T4 plot window (`profile`): K1, K3, Fill, Left, ⌘M | partly | **yes** | real clicks |
| T5 ⌘< around three windows | yes (developer) | **not run**: synthetic ⌘< and ⌘` do nothing, as before | – |
| T6 Preferences, fixed size | partly | **yes**: Fill, Zoom and Full Screen grey, the green button does nothing | real clicks |
| T7 ⌘M on the quit dialog | yes | **yes**: not minimized, in front of Statistics and the main window | real keys |
| **T8 popup menus** | not run | **partly**: Fill with a menu open works, and the menu closes on a click outside. **NO**: the menu opens behind a raised dialog | real clicks, baseline |
| **T9 ⌘F and Fn+F** | yes (developer) | **NO, as before the branch**: the panels stay hidden after ⌘F and then Exit Full Screen | real keys, code |
| T11 ⌘Z, ⌘Y in the editor | yes (developer) | **yes** | real keys |
| T12 the editor's menu bar | yes | **yes** | screenshot |
| **T16 dialogs over full screen** | yes | **partly**: first opening of Statistics, Preferences, quit dialog and ⌘O is on top of the full-screen window. **NO**: a dialog shown on the desktop earlier opens on the desktop again | real clicks, baseline |
| T17 quit dialog and another app | yes | **yes**: stays behind TextEdit | real clicks |
| T18 Curves and Statistics, click in the image | yes | **yes** | real clicks |
| T19 Aberration Inspector, light curve: ⌘M | yes | **yes**: only the dialog is minimized | real keys |
| T20 two dialogs, switch app and back | yes | **yes** | real clicks |
| T21 closed, minimized and open dialogs, switch app | yes | **yes**, with Preferences closed, Curves minimized, Statistics open | real clicks |
| **Minimized dialog while Siril hides another one** | not a case | **NO**: it comes back from the Dock, 2 of 2 | real clicks |
| T22 ⌘Q and ⌘O with Statistics open | yes | **yes** | real keys |

## What the trial found

**Fault 1: popup menus in the main window open behind a raised dialog.**

- Steps: open Statistics, then the Image Processing or Tools menu in the main window's toolbar. Expected: the
  menu is on top. Result: Statistics covers the part of the menu under it, and its items cannot be clicked
  there.
- Seen every time, with Image Processing and Tools. Curves' own dropdown, opened from Curves, is on top.
- `origin/master`: the menu is on top of Statistics. So the branch brings it in.
- Likely cause, not traced: the dialog has level 3 (`NSFloatingWindowLevel`), and the menu's popup window
  does not get a higher level.

**Fault 2: a minimized dialog comes back from the Dock when Siril hides another minimized dialog.**

- Steps: minimize Aberration Inspector, minimize Automated light curve, then open Curves from the menu.
  `siril_open_dialog` hides the light-curve dialog (`dialogs.c:242-252`). Result: Aberration Inspector is
  restored, in front of Curves.
- Seen 2 of 2: once with the light-curve dialog opened through `lldb`, once with only real clicks.
- Control: closing Statistics with its Close button, with three minimized windows, restored none.
- `origin/master` cannot get there, since a dialog cannot be minimized on its own there. The cause is not
  traced. One possibility is GTK picking a new key window when the hidden one goes, but that is not checked.

**Fault 3 (T16): a dialog that was shown on the desktop opens on the desktop when the main window is in full
screen.**

- Steps: open and close Statistics, enter full screen in the main window, press ⌥S. Expected: Statistics
  opens on top of the full-screen window. Result: macOS switches to the desktop Space, Statistics is shown
  there, and TextEdit becomes the active app. The same with Preferences, 2 of 2.
- Control: in a fresh Siril, the first opening of each in full screen works, also after another dialog was
  opened. The file window (⌘O) works also after it was shown on the desktop, since it is a child window.
- `origin/master` opens both as their own full-screen windows, so T16 was not met there either. The branch
  changes it, but does not meet it for a dialog that is reused.
- Read with `lldb`: Preferences has `FullScreenNone` and is not on the full-screen Space. The code marks a
  dialog `FullScreenAuxiliary` only when it is `FullScreenPrimary` (`use_main_full_screen_space`,
  `macos_windows.c:154`), so a fixed-size dialog is never marked. Why a resizable one, Statistics, also goes
  to the desktop is not traced.
- Worse when it meets a modal dialog: with the quit dialog open in full screen, ⌘P opened Preferences on the
  desktop. A click on Cancel in the quit dialog then switched Space without cancelling it, and Preferences
  could not be closed. Tab and Space in the quit dialog got out of it. ⌘P being reachable while a modal
  dialog is open is Siril's own behaviour.

**T9 is not met, and it is not this branch.** After ⌘F and then Exit Full Screen, the toolbar and the side
panel stay hidden until ⌘F is pressed again. After Enter Full Screen and then ⌘F, the side panel ends hidden,
since `is_extended` is still set from the earlier ⌘F. `full_screen_activated` (`siril_actions.c:186-211`)
reads only the window state and a static flag, and the branch does not change that file. Open question 1
already says that both stay as they are. T9's expectation should be changed, or the case moved to its own
issue.

**For a person to judge**

- The Python editor can be the active window and still have Statistics in front of it, since dialogs are
  raised and the editor is not. Decided 2026-12-17 for another app, but not for the editor itself.
- With the main window in full screen, dialogs that were open on the desktop stay there.
- With unsaved text in the editor, ⌘Q in full screen asks in front of the editor on the desktop and switches
  Space. The question belongs to the editor, so that may be right.
- Escape does not close the quit dialog, in `origin/master` too.
- Warnings: `gdk_surface_thaw_updates` came 5 times in each of the two runs and `gdk_frame_timings_*` a few
  times. Both are known from GTK. `Trying to snapshot GtkGizmo ... without a current allocation` came once at
  startup in the first run, and `Window move completed without beginning` once, from AppKit. Neither came in
  the second run.

## For later
- The `gtk-interface-color-scheme` warning in `callbacks.c`: its own issue for Siril, not this branch.
- The pointer over the divider between the image and the side panel (from `learning.md`, its own issue).
- The other calls to `gtk_window_set_transient_for` outside `siril_open_dialog` still make child windows
  (slice 5).
- The start page shows the commit from when the build folder was configured (`a420becf1`), not the build.
- A dialog that is itself in full screen: another dialog opened from it may get its own full-screen window.
- T9: ⌘F and macOS full screen do not know of each other (`siril_actions.c:186`). Siril's own code.
- After ⌘F and back, the side panel came back too narrow to use and had to be dragged out.
