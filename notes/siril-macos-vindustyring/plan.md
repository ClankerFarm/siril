# Siril: native window management on macOS

**Branch:** `0001-macos-vindustyring` in `github.com/ClankerFarm/siril`, made from Siril `master`.

**Goal:** Every Siril window on macOS behaves as in other Mac apps: native traffic-light buttons, a
Window menu with macOS's own items, and the usual shortcuts for moving and resizing windows. The
change is sent to the Siril project as a merge request.

## What remains, in order

- Next action: merge PR #3, when the developer asks and `macos-build` is green on the last commit

## Out of scope

- Moving the code to a new GTK version (Siril `master` is already on GTK4)
- Theme and looks, performance and other macOS improvements
- Changes to how Siril behaves on Linux and Windows
- The issue that windows move to an external screen (#657 at Siril)

## Done

- 2026-12-05 — Slice 1: test app with GTK 4.24.2, results in `spike.md`. Recommendation: go on, with six changes to the plan.
- 2026-12-05 — Slice 2, except K10: Siril builds locally without new Homebrew packages (the build turns off libxisf and needs paths to libomp and Homebrew's headers), T10 gives 28 of 28 OK, and the baseline is in `baseline.md`. New finding: Fn+Ctrl+arrow and Fn+Ctrl+R do not work in Siril, but they worked in the test app. Slice 4 must explain it before K4 can be met.
- 2026-12-05 — Slice 2, K10: `macos-build` is green on d398bbdeb in draft PR #3 (28 OK, 0 failed, 5 min 12 s).
- 2026-12-05 — Slice 3: Minimize (⌘M), Zoom and Bring All to Front are inserted into `NSApp.windowsMenu` (`siril_macos_complete_window_menu`). K3 and ⌘M are checked in the main window, Statistics and the Python editor. Not checked: the plot window, T6, T12, and where `Gdk-CRITICAL gdk_surface_thaw_updates` and `GLib-GIO-CRITICAL g_task_return_int` come from. Both came in the run with slice 3 but never in slice 2. All of it goes to `/cw-trial`. Finding: dialogs from `siril_open_dialog` are child windows of the main window (`dialogs.c:258`), so Fill hit the main window and the dialog was minimized with it. Moved to slice 5, agreed with the developer.
- 2026-12-05 — Slice 4: Siril's ⌘-key monitor now lets the Window-menu items (⌘M) and "Move focus to next window" (⌘<, ⌘`, and with Shift ⌘> and ⌘~) through to AppKit (`is_window_menu_shortcut` in `OS_utils.c`). This matters only for older GTK, where the monitor fires. With GTK 4.24 it never does (`GtkMacosContentView`). Measured with real keys by the developer, using a key logger that is not committed: with GTK 4.24 and slice 3 every key reaches AppKit. Fn+Ctrl+← (arrives as Home, keyCode 115), Fn+Ctrl+R, Fn+Ctrl+F, Fn+Ctrl+C and ⌘< worked in the main window and Statistics. That contradicts the baseline from slice 2, where Fn+Ctrl+arrow, R and ⌘< did not work. The cause is not found, but slice 3 (the Window menu) is the only change in between. Measured with synthetic keys and the monitor forced on, as with older GTK: ⌘M minimizes only with the change, and ⇧⌘M and ⌘O still go to Siril. T10: 28 of 28 OK. Not checked: K4 and K6 in the Python editor and the plot window, T5, T7, T8 and T9. They go to `/cw-trial`. Deviation: AppKit's items Fill, Center and Move & Resize are not `NSMenuItem`s in `NSApp.windowsMenu`, so the exemptions do not cover them. They have no ⌘ and pass the monitor anyway. The diff is 32 lines against the estimate 15–30.
- 2026-12-05 — Slice 5: one hook in a new file, `src/gui-gtk4/macos_windows.c`, listens to `gtk_window_get_toplevels()`, which covers all windows, also those not attached to the app. It turns on native traffic lights for all headerbars, turns off full screen for windows that cannot be resized, and keeps modal windows from being minimized. `siril_open_dialog` sets `transient_for` only on modal dialogs on macOS, so the others are no longer child windows of the main window (decided with the developer). Checked by the developer: T6, K2, T3, T4 and T7. Checked by Claude in Siril-dev: K1 in Statistics, and Fill and Minimize hit only Statistics. T10: 28 of 28 OK. Deviation: the five existing calls to `use_native_controls` stay, so fewer upstream files change. T7 failed first, because ⌘M minimized the quit dialog, and was fixed in the hook. The license header, `#include` and the meson line are not behind `#ifdef OS_OSX`, accepted as an exception in K11. The diff is about 135 lines against the estimate 30–60, mostly the new file. The 28 other calls to `gtk_window_set_transient_for` are unchanged, so those windows are still child windows. Finding for `/cw-trial`: the Window menu does not show the main window in its list of open windows (K3, slice 3). The developer saw no list in the main window, and Claude saw only "Statistics".
- 2026-12-05 — Trial on `569553cd9`: the test run 28 of 28 OK, K11 OK with the agreed exceptions, the Window menu has all items. Finding: the Window menu shows no list of open windows (K3). The key cases T3–T5, T8, T9, T11, T12, K7 and K8 were left to the developer.
- 2026-12-06 — Manual check of the trial: the developer reported that everything worked.
- 2026-12-06 — Bug slice K3: the main window (`control_window`) had no GTK title, and AppKit leaves windows with an empty title out of the Window menu's list. Class: platform and runtime. Confirmed with `lldb` in a running Siril: `title` was empty and `excludedFromWindowsMenu` 0, and with `setTitle:` the window appeared at once. Fixed in `main.c` with `gtk_window_set_title(control_window, "Siril")` in the existing `OS_OSX` block. Checked by Claude: the Window menu shows "Siril", with Preferences open it shows "Preferences" and "Siril", and choosing "Siril" makes the main window the main window. T10: 28 of 28 OK. Search for the same class: all other windows in `uifiles/` and in the code have a title, except `siril_intro.c` (the tour) and message dialogs with an empty title, which are modal. The diff is 4 lines.
- 2026-12-06 — Trial on `a419cab07`: the test run 28 of 28 OK locally and in CI, K11 OK, K3 now met. Unsettled: grey Fill and Full Screen in the background, and one switch to "Siril" from the list that did not take. See `trial.md`.
- 2026-12-06 — Manual check of the trial on `a419cab07`: both unsettled points work with Siril in front, and ⌘< goes around three windows. All OK.
- 2026-12-16 — Bug review at `high` (see *Review*): five of eight findings fixed, three wait for a check on a Mac. T10: 28 of 28 OK. The new rule for ⌘<, ⌘>, ⌘` and ⌘~ gives the right answer for 14 of 14 synthetic key events run against the code. The notes and the workflow are translated to English.
- 2026-12-17 — After the bug review: the developer checked T16 and T17 on `2220db62e`, and both work. T18: dialogs now stay in front of the main window through their window level (`update_window_level` in `macos_windows.c`), only while Siril is the active app. Measured first in a small test app: Fill works on a raised window, ⌘M minimizes only the dialog, and lowering the level gives a random order unless the window is also placed above the main window. Checked by Claude in Siril-dev with `lldb`, calling the code for both transitions with Preferences (free) and About (child window) open: both stay in front of the main window in every step, at level 3 when active and 0 when not. T10: 28 of 28 OK. Not checked with Siril in front: real clicks, Fill, Fn+Ctrl and ⌘< on a raised dialog, and T16 and T17 again.
- 2026-12-16 — Trial on `7d7e18a5f`: the test run 28 of 28 OK and K11 OK. One fault: a minimized dialog comes back from the Dock when Siril loses focus. It came with `349d1a935`. The cases that need Siril in front are not run. See `trial.md`.
- 2026-12-16 — After the trial: three faults in the window order fixed in `macos_windows.c` (minimized dialogs, modal dialogs and child windows), checked with real clicks. T10: 28 of 28 OK. T16 fails for resizable dialogs. See `trial.md`, *Follow-up*.
- 2026-12-16 — Dialogs open on top of the main window in full screen, and closed dialogs no longer come back when Siril loses focus (`macos_windows.c`). Checked with real clicks. T10: 28 of 28 OK. See `trial.md`, *Follow-up*.
- 2026-12-17 — Trial on `4c809a5ec`, with real clicks and a baseline build of `origin/master`: T10 28 of 28 OK, CI green, K11 OK. Three faults: popup menus in the main window open behind a raised dialog, a minimized dialog comes back when Siril hides another minimized one, and a dialog shown on the desktop opens there again when the main window is in full screen (T16). T9 is not met, from Siril's own code. See `trial.md`.
- 2026-12-20 — Manual check of the trial on `4c809a5ec`: the developer saw all three faults (popup menus behind a raised dialog, a minimized dialog that comes back from the Dock, T16 for a reused dialog). T5 (⌘< around three windows) and the Fn keys pass.
- 2026-12-22 — Bug slice for the three faults in `trial.md`. Class: platform for 1 and 3, logic for 2. Each was reproduced on the old build and run again on the new one. T10: 28 of 28 OK.
  1. Popup menus: AppKit gave the menu the level of the main window (0) when GTK attached it. `add_child_window` now restores the popup level (101). Checked with real clicks with Curves open.
  2. The minimized dialog: hiding another dialog was not the cause. Each redraw of the image ran `redraw_aberration_inspector`, which opened the dialog again (`ccd-inspector.c`). On macOS a redraw now only updates its panels. Checked with real clicks: it stays in the Dock when Curves opens, and the menu still brings it back.
  3. T16: a dialog that is hidden when the main window is in full screen now moves to the active Space when it is shown, and only then. Checked on the final code with a script that calls Siril and AppKit: Statistics and Preferences shown on the desktop before, both opened again in full screen, one open on the desktop that stays there, one minimized that is restored, and a switch to TextEdit and back with Statistics and the quit dialog open. Real clicks were used on the version before the last fix (see *Review*): reused Statistics, and Preferences, ⌘O and the quit dialog opened for the first time. They run again in the trial.
  Deviation: `ccd-inspector.c` is one more changed upstream file, all behind `#ifdef OS_OSX`. There is no automatic test, as decided for the macOS code.
- 2026-12-22 — Trial on `3d78c7b72`, with real clicks: the three faults from the last trial are fixed. T10 28 of 28 OK, `ci` green, K11 OK, `macos-build` lost to a missing runner. Two new faults: in full screen the quit dialog fills the screen when a dialog is active (T16), and ⌘Q brings some minimized windows back from the Dock. See `trial.md`.
- 2026-12-22 — Bug slice for the two faults in `trial.md`. Class: platform for 1, logic for 2. Both were reproduced in the trial on `3d78c7b72` and run again with real clicks on the final code. T10: 28 of 28 OK. K11 OK for `callbacks.c`.
  1. The quit dialog in full screen: `add_child_window` now also acts when the main window is in full screen, not only the parent. Checked: ⌘Q with Statistics active, ⌘Q with Preferences active, and the question about unsaved script changes with Statistics active all open on top. A switch to TextEdit and back with the quit dialog open keeps it there, and a dropdown in Preferences opens on top.
  2. Minimized windows: `siril_get_active_window` skips them on macOS, and the callers then use the main window. Checked: the script editor stays in the Dock through ⌘Q and Cancel, also with unsaved text. With every window minimized, ⌘Q brings back only the main window, with the question on top.
  Not run, for the trial: `nina_light_curve`, the other questions that use the active window as parent, ⌘Q in full screen with a dialog left open on the desktop, and ⌘Q after a dialog is closed. There is no automatic test, as decided for the macOS code.
- 2026-12-22 — Trial on `f6f59e458`, with real clicks: both ⌘Q faults are fixed, also in the cases the bug slice left open, and no new faults in this branch were found. T10 28 of 28 OK, `ci` green, K11 OK, `macos-build` lost to a missing runner. T5 and the Fn keys were not run. See `trial.md`.
- 2026-12-22 — Manual check of the trial on `f6f59e458`: the developer reports that T5 (⌘< around three windows), the Fn keys, ⌘Q in full screen with Statistics active, and ⌘Q with the script editor minimized all work. The three points to judge are accepted, see the decision below.
- 2026-12-22 — K10: `macos-build` is green on `572c09f1b` (28 OK, 0 failed), which has the same code as `f6f59e458`; only notes differ.
- 2026-12-22 — Bug slice from the whole-change review: the native file panel opened behind a raised dialog. Class: platform. `update_sheet_level` in `macos_windows.c` raises the panel while Siril is active and puts it back just above its parent when it is not. T10: 28 of 28 OK. Measured in a small AppKit test app, not yet in Siril: T23 goes to the trial.
- 2026-12-22 — Trial on `37e450230` and `190b54b70`, with real clicks: on `1d107725c` Statistics covered the file panel, and now the panel is in front (T23). The first fix hid the question about replacing a file behind the panel; fixed in `190b54b70`, class platform (`update_sheet_levels`). T10: 28 of 28 OK. The cases the change cannot reach were not repeated. See `trial.md`.
- 2026-12-22 — Bug slice from the second whole-change review: with the main window minimized, a dialog covered the application the user switched to. Class: platform. `update_all_window_levels` in `macos_windows.c` now puts such a dialog last. T10: 28 of 28 OK. Measured in a small AppKit test app, not yet in Siril: T24 goes to the trial.
- 2026-12-22 — Bug slice from the bug hunt (see *Review*): seven faults, class platform for 2, 3, 5 and 7, logic for 1, 4 and 6. Each was seen in Siril on `b6d437af1` and was gone on the new code, with a test library loaded into Siril-dev that calls Siril's own actions and AppKit. No real clicks. T10: 28 of 28 OK, K11 OK.
  1. A minimized dialog chosen again in the menu was closed or reset, and the work in it was lost. It now comes back as it was.
  2. A popup without autohide, such as the command completion list, stayed in front of other applications (`update_popup_levels`).
  3. A main window minimized while the quit dialog was open came straight back. GTK shows a window without Miniaturizable again when nothing has the focus, so `miniaturize:` is overridden for modal windows instead.
  4. Closing a dialog brought a minimized main window back, when the dialog was active as the main window was minimized.
  5. Maximize in the title bar menu of the file browser put it behind the raised dialogs.
  6. A click on a star brought a minimized star list back.
  7. The Window menu had two separators in a row.
  Deviation: `curves.c`, `histogram.c`, `siril_actions.c` and `PSF_list.c` are four more changed upstream files, all behind `#ifdef OS_OSX`.
- 2026-12-23 — Trial on `fae5d59ae`, with real clicks: T7 and T24 to T29 pass, and so do the repeated cases about window order. T10: 28 of 28 OK, K11 OK, `ci` and `macos-build` green on `a5943e9ba`. One fault was found that `origin/master` has too: after ⌘Tab away and back with a menu open, the keyboard is dead until a click. See `trial.md`.
- 2026-12-23 — The developer approved the trial on `fae5d59ae` as it is, after the list for the manual check. Results for the single points on that list were not reported.

## Decided

- 2026-12-23 — The points to judge in `trial.md` are accepted as they are, and nothing more is fixed on this branch for them: the keyboard that is dead after a switch of application with a menu open (`origin/master` has it too), the second click on a button in a window that is not active, Statistics in front of an open file panel while another application is active, and the unsettled `gdk_macos_monitor_get_workarea` warning (the developer).
- 2026-12-22 — The three points to judge in `trial.md` are accepted as they are: ⌥S in full screen switches to the desktop when Statistics is open there, Statistics and Curves are behind the main window while the quit dialog is open and another app is active, and Cancel on ⌘Q in full screen shows an editor with unsaved text in its own full-screen window (the developer, after the manual check).
- 2026-12-20 — T9 is dropped from this branch. ⌘F and macOS full screen not knowing of each other is Siril's own code (`siril_actions.c:186-211`) (the developer, after the manual check).
- 2026-12-20 — The Python editor may be the active window with a raised dialog in front of it, and dialogs that are open on the desktop may stay there when the main window goes to full screen (the developer, after the manual check).
- 2026-12-16 — Fn+Ctrl+↑ and ↓ do not have to work on Curves (the developer, after the manual check).
- 2026-12-16 — The Python editor may be in front of the dialogs while another app is active (the developer).
- 2026-12-17 — Dialogs stay in front of the main window when the user clicks in the image (the developer, T18). They keep their own minimize, Fill and Fn+Ctrl, so they are raised by window level and are not child windows again. The Python editor and plot windows are separate windows and are not raised.

- 2026-12-06 — K3 is not narrowed. The list of open windows in the Window menu is fixed in a bug slice before PR #3 is made ready (the developer, after `/cw-review`).
- 2026-12-05 — Slice 5: dialogs from `siril_open_dialog` are no longer child windows on macOS, except modal ones. The hook is in a new file, and the five calls to `use_native_controls` stay.
- 2026-12-04 — The developer approved the plan, after the plan check and the decision on ⌘W.
- 2026-12-04 — Track: **Normal**. The change affects how the GUI behaves. It does not touch security, data, other systems or the network, and brings no new architecture.
- 2026-12-04 — ~~The code lives in a fork on GitLab.~~ Replaced the same day by the next line, because the developer has no GitLab account.
- 2026-12-04 — The code lives in a public repository in the organization ClankerFarm, `ClankerFarm/siril`. It has Siril's history from `master` and the remote `upstream` to `gitlab.com/free-astro/siril`. It is public because Siril is GPL-licensed and macOS builds in GitHub Actions are free only for public repositories. A local clone is used to build and test.
- 2026-12-04 — The contribution is sent to Siril on GitLab, as a merge request or as a patch attached to an issue, with `master` as its base. The GitLab account is made only when the change is ready. Until then PRs and review are on GitHub, against `master` in `ClankerFarm/siril`.
- 2026-12-04 — Features: (a) macOS's native traffic lights and the menu on the green button, (b) a Window menu with Minimize (⌘M), Zoom, Fill, Center, Move & Resize (the Fn+Ctrl shortcuts) and Bring All to Front, (c) macOS's shortcut for switching between windows (⌘< on a Norwegian keyboard, ⌘` on an American one), (d) full screen with Fn+F.
- 2026-12-04 — Covers the main window, dialogs and separate windows. Popup menus and tooltips are not included.
- 2026-12-04 — A small test app is built before Siril is changed. It lives in a scratch folder and is not passed on.
- 2026-12-04 — Linux and Windows must not change. All new code is behind `#ifdef OS_OSX` (Siril's usual way, instead of `GDK_WINDOWING_QUARTZ` from GTK3).
- 2026-12-04 — Done when the developer has gone through the checklist for (a)–(d) and a GitHub Actions job that builds Siril on macOS is green. Linux and Windows are checked by the `#ifdef OS_OSX` requirement, and by Siril's own testing when the contribution is sent.
- 2026-12-04 — Build tools and dependencies are installed locally with Homebrew. Siril is built locally, because each round is much faster than in the cloud and the testing must happen on the Mac anyway.
- 2026-12-04 — Builds on GTK4 in `master`. Version 1.4.5 uses GTK3, but that code is removed in `master`. The test app therefore also uses GTK4.
- 2026-12-04 — ~~The ⌘-key monitor gets a list of exemptions for ⌘M, ⌘` and ⌃⌘F.~~ Replaced 2026-12-05, see below.
- 2026-12-04 — ⌘W keeps Siril's meaning "close the image" in the main window and is not on the list of exemptions. In dialogs ⌘W closes the window if slice 1 shows that GTK does so.
- 2026-12-04 — The traffic lights and the Window menu are set up in one place and cover all windows, instead of changing the 66 windows one by one.
- 2026-12-04 — No unit tests for the macOS code. It is checked by hand on the Mac, and the build is checked by the macOS job in GitHub Actions.
- 2026-12-05 — The developer approved the six changes from `spike.md`: K7 and T9 use Fn+F instead of ⌃⌘F. K6 and T5 use macOS's shortcut for switching windows (⌘< on a Norwegian keyboard). Slice 3 inserts Minimize, Zoom and Bring All to Front into `NSApp.windowsMenu` instead of making a menu bar. Slice 4 first measures whether the monitor is needed with GTK 4.24, and the exemptions let through the keys in the Window menu plus ⌘< and ⌘`. Slice 5 uses another hook than `window-added` and turns off full screen for fixed-size windows. T6 also checks full screen on fixed-size windows.

## Facts from the code (master 53828ab, 2026-11-27)

- Native traffic lights are already turned on in five files with `gtk_header_bar_set_use_native_controls`: `main.c:575` (the main window), `sequence_list.c:85`, `about_dialog.c:91`, `file_browser.c:3017` and `pixelmath.c:1286`. All are behind `#if defined(OS_OSX) && GTK_CHECK_VERSION(4, 18, 0)`.
- Siril requires GTK 4.12 (`meson.build:269`), while that function requires 4.18. New code that uses it must therefore be behind the same `GTK_CHECK_VERSION(4, 18, 0)`.
- Windows: 66 in `uifiles/` (61 `GtkWindow` and 5 `GtkApplicationWindow`) and `GtkShortcutsWindow` in `siril-shortcuts.ui`. Another 13 windows are made in code with `gtk_window_new()`, for example `message_dialog.c:225` and `siril_plot.c:724`. 5 windows have a headerbar: 3 from `.ui` and 2 made in code.
- `siril_open_dialog(id)` (`dialogs.c:224`) is called 74 times. The windows from `gtk_window_new()` and the Python editor (`python_gui.c:2716`) do not go through it.
- Only `control_window` is attached to the `GtkApplication` (`main.c:567`). The signal `window-added` therefore probably does not catch the dialogs. Slice 1 checks it.
- Siril never sets a menu bar with `gtk_application_set_menubar` and has no Window menu. GTK itself adds Settings and About to the Application menu (`main.c:578-582`).
- `siril_macos_fix_keyboard_shortcuts()` (`OS_utils.c:1278-1298`) sends all ⌘ keys in GDK windows to GTK and does not pass them on (`return nil`). The Fn+Ctrl shortcuts have no ⌘ and so already get through.
- Siril already has these shortcuts: ⌘W closes the image or sequence (`callbacks.c:2059`), ⌘F is Siril's own full screen, which also hides panels (`callbacks.c:2061`), and ⌘O opens (`callbacks.c:2053`). In the Python editor "redo" is ⌘Y (`python_gui.c:264`).
- The red button in the main window quits Siril (`siril_quit`, `callbacks.c:3297`). It asks about unsaved scripts, and whether you are sure if `silent_quit` is off. Unsaved images are not checked.
- GTK4 Siril does not save window positions, only size and whether the window is maximized (`callbacks.c:3193-3247`).
- Siril's own test run needs `-Dcriterion=true` (`meson_options.txt:99`). Without it, zero tests run.
- Siril's automated testing is set up for GitLab (`.gitlab-ci.yml`) and does not run on GitHub. The macOS job there runs only in Siril's own project (`.gitlab-ci.yml:207`), and the Linux and Windows jobs do not compile code behind `OS_OSX`.

## Acceptance criteria

The developer checks each point by hand on the Mac, by name, in the main window and in the Statistics
dialog (`StatWindow`) unless something else is stated. It needs macOS 15 or newer, because the Fn+Ctrl
shortcuts came then.

- **K1:** The window has macOS's own traffic-light buttons at the top left, and there are no GTK-drawn buttons on the right.
- **K2:** Holding the pointer over the green button shows macOS's menu with Fill, Center, Move & Resize and Full Screen.
- **K3:** The menu bar has a Window menu with Minimize, Zoom, Fill, Center, Move & Resize and Bring All to Front, and below them a list of open Siril windows.
- **K4:** Fn+Ctrl+F fills the screen, Fn+Ctrl+C centres the window and Fn+Ctrl+arrow puts the window in one half. Fn+Ctrl+R puts the window back.
- **K5:** ⌘M minimizes the window.
- **K6:** macOS's shortcut for "Move focus to next window" (⌘< on a Norwegian keyboard) switches between open Siril windows.
- **K7:** Fn+F turns macOS's full screen on and off.
- **K8:** ⌘W closes the image in the main window, as before. In the Statistics dialog ⌘W closes the dialog, if slice 1 shows that GTK does so. Otherwise nothing happens there.
- **K9:** ⌘O and ⌘F in the main window, and ⌘Z and ⌘Y in the Python editor, work as before.
- **K10:** The GitHub Actions job `macos-build` in `ClankerFarm/siril` is green on the last commit. It builds Siril with `-Dcriterion=true` and runs `meson test --no-suite perfs`.
- **K11:** Every line added or changed in `src/` is behind `#ifdef OS_OSX` or `#if defined(OS_OSX)`. Checked with a script over `git diff master` in `/cw-trial`. Agreed exceptions: the license header, `#include` lines and header guard in `macos_windows.c` and `.h`, the source line in `src/meson.build`, and all of `src/tests/meson.build`, where `if platform_osx` picks the value and Linux and Windows keep the old one.

## Test cases

Window management needs no image data. Where an image must be open, a synthetic test image from
Siril's own tests or an empty image made in Siril is used.

**Normal cases**
- **T1:** The main window is checked against K1–K8. Expected: all work.
- **T2:** The Statistics dialog (`StatWindow`, which has no headerbar of its own) is checked against K1–K8. Expected: all work.
- **T3:** The Python editor, which is not opened through `siril_open_dialog`, is checked against K1, K3 and K4. Expected: all work.
- **T4:** A plot window (`siril_plot.c`, made with `gtk_window_new()`) is checked against K1, K3 and K4. Expected: all work.
- **T5:** With three Siril windows open, press ⌘< repeatedly. Expected: focus goes around all three, and only Siril windows are included.

**Cases that must fail or do nothing**
- **T6:** Fn+Ctrl+F, Fn+F and the green button on a dialog that cannot be resized. Expected: the window keeps its size, Fill and Full Screen are grey in the Window menu, the window does not go to full screen, and no GTK warning shows in the terminal.
- **T7:** ⌘M while the message dialog "Are you sure you want to quit?" is open. Expected: the dialog is not minimized and stays in front of the main window, and Siril does not crash.
- **T8:** Fn+Ctrl+F while a popup menu is open. Expected: no windows disappear, and popup menus still close on a click outside. The latter is the old bug `siril_macos_fix_popover_autohide` was made for.
- **T9:** ⌘F and then Fn+F in the main window, and then the other way round. Expected: as decided in open question 1. The panels end as they were before the first key.

**Added by the bug review, 2026-12-16**
- **T16:** Fn+F in the main window, then open Settings (cannot be resized) and Statistics (can be). Expected: both open over the full-screen window, and macOS does not switch Space. The same for the quit dialog (⌘Q) and the file window (⌘O).
- **T17:** Open the quit dialog, then click a window in another app that overlaps it. Expected: the Siril dialog does not come forward over the other app.
- **T18:** Open a non-modal dialog that works on the image, such as Curves, and click in the image. Expected: the dialog stays in front of the main window, and ⌘M, Fill, Fn+Ctrl+arrow and ⌘< still work on it.
- **T19:** `edge_dialog` (aberration inspector) and `nina_light_curve` (automated light curve). Expected: ⌘M minimizes only the dialog.
- **T20:** Open two dialogs, switch to another app whose window overlaps them, and switch back. Expected: the dialogs do not cover the other app, and they are in front of the main window again afterwards.
- **T21:** Minimize a dialog with ⌘M and switch to another app. Expected: it stays in the Dock. Open and close Settings first. Expected: it stays closed.
- **T22:** With Statistics open and the main window in front, press ⌘Q, and then ⌘O. Expected: the quit dialog and the file window open in front of Statistics.

**Added by the whole-change review, 2026-12-22**
- **T23:** With Statistics open over the middle of the main window, choose Open and Save As in the script editor (the native file panel, not Siril's file window). Expected: the panel opens in front of Statistics. Switch to another app and back with the panel open. Expected: it does not cover the other app, and it is in front of Statistics again afterwards. Save As with a name that exists. Expected: the question about replacing the file is in front of the panel. The same with the main window in full screen, and with a folder button in Preferences.

**Added by the second whole-change review, 2026-12-22**
- **T24:** With Statistics and Preferences open, minimize the main window, and switch to another app whose window overlaps them. Expected: the dialogs do not cover the other app. Switch back. Expected: they are in front again in the same order, and the main window stays in the Dock until the user brings it back.

**Added by the bug hunt, 2026-12-22**
- **T25:** Open Curves, draw a curve and press ⌘M. Choose Curves in the menu again. Expected: it comes back with the curve. The same for a histogram stretch, the frame list, the profile button, RGB composition and star recomposition, without a question about closing the image, and for the plate solver and the colour calibrations with changed fields.
- **T26:** Type `lo` in the command line so that the list opens, and switch to another app that overlaps it. Expected: the list does not cover the other app. The same with a menu open and ⌘Tab.
- **T27:** Press ⌘Q and minimize the main window with its yellow button. Expected: it stays in the Dock, and comes back with the question. The question itself cannot be minimized (T7).
- **T28:** With Statistics active, minimize the main window with its yellow button and close Statistics. Expected: the main window stays in the Dock. Also: run Dynamic PSF, minimize the star list and click a star. Expected: the list stays in the Dock.
- **T29:** With Statistics open, press ⌘O, right-click the title bar of the file window and choose Maximize, then Restore. Expected: it stays in front of Statistics.

**Security:** not applicable. The change reads no input, uses no secrets, does not go on the network and asks for no new permissions.

**The result read back**
- **T10:** Siril's own test run gives a summary. With `meson setup -Dcriterion=true` and `meson test --no-suite perfs` the number of tests must be above 0, and all must be green.

**Regression**
- **T11:** K9 in the main window and the Python editor.
- **T12:** The Python editor still has its own menu bar inside the window.
- **T13:** T10 runs again after the last slice.
- **T14:** K10 after the last push.
- **T15:** K11 over the whole diff against `master`.

## Slices

### Slice 1: test with a small GTK4 app
- **HITL.** First slice of something new, and the developer must press the keys.
- **Blocked by:** none.
- **Files:** a GTK4 app of about 100 lines in a scratchpad, not in any repository. It makes windows the way Siril does: one main window attached to the app, one window from GtkBuilder without `set_application` and one from `gtk_window_new()`. Results go in `notes/siril-macos-vindustyring/spike.md`.
- **Answers:**
  1. Does `gtk_header_bar_set_use_native_controls` give the menu on the green button (K2)?
  2. Does a window without its own headerbar get macOS buttons or GTK buttons? Must it have a headerbar for the native buttons to be turned on?
  3. Does a `Window` menu in `gtk_application_set_menubar` give macOS's own items, or must `NSApp.windowsMenu` be set with Objective-C? Does the list of open windows also show windows not attached to the app?
  4. Do Fn+Ctrl+F and ⌘M work in the test app?
  5. Does a copy of Siril's ⌘-key monitor block ⌘M, ⌘` and ⌃⌘F, and does the list of exemptions work for all three?
  6. Does `window-added` fire for the windows not attached to the app? If not: which hook catches all three windows?
- **Test cases:** K1–K7 on the three windows in the test app, and T6.
- **Diff:** 0 lines in Siril.

### Slice 2: local build of Siril and the baseline
- **HITL.** It installs Homebrew packages on the Mac.
- **Blocked by:** none.
- **Files:** `.github/workflows/macos-build.yml`, which is left out of the contribution to Siril, and `notes/siril-macos-vindustyring/baseline.md`. The baseline holds the build steps and the results: K1–K9 before the change, the GTK version from Homebrew (must be 4.18 or newer) and whether Siril has a Window menu today. The local recipe and the Actions job use the same Homebrew packages.
- **Test cases:** T1–T4, T10, T11 and T12 before the change, and K10 on `master`.
- **Diff:** about 40–70 lines of YAML, none in `src/`.

### Slice 3: Window menu in Siril
- **HITL.** The first change in Siril, and it must be checked by hand.
- **Blocked by:** 1 and 2.
- **Files:** `src/core/OS_utils.c` and `.h` (Objective-C) and a call from `src/main.c`. No `gtk_application_set_menubar`: Minimize (⌘M), Zoom and Bring All to Front are inserted into `NSApp.windowsMenu`, which GTK already makes and macOS fills with the rest (slice 1).
- **Test cases:** K3 and K4 in T1–T4, and T6 and T12.
- **Diff:** about 20–40 lines.

### Slice 4: the ⌘ shortcuts get through
- **AFK.** The developer checks the keys at the end, in `/cw-trial`.
- **Blocked by:** 3. ⌘M needs a menu item to hit.
- **Files:** `src/core/OS_utils.c`. With GTK 4.24 the monitor does not fire (`GtkMacosContentView`), and GTK gets the ⌘ keys itself (slice 1). Slice 2 measures whether ⌘O, ⌘W and ⌘F work in Siril without the monitor. The monitor gets exemptions that let through everything with a `keyEquivalent` in `NSApp.windowsMenu`, plus ⌘< and ⌘`, so it also works with older GTK where the monitor fires.
- **Test cases:** K5–K9, T5, T7, T8, T9 and T11.
- **Diff:** about 15–30 lines.

### Slice 5: native traffic lights in all windows
- **HITL.** A visual change that covers many windows.
- **Blocked by:** 3. Both slices change `src/main.c`, so they run one after the other.
- **Files:** `src/gui-gtk4/dialogs.c` (`siril_open_dialog`) and the places with `gtk_window_new()`, or one global hook in Objective-C (`NSWindowDidBecomeKeyNotification`) in `src/core/OS_utils.c`. `window-added` is not enough (slice 1). Windows without a headerbar get native buttons without a change. The hook turns off full screen (`NSWindowCollectionBehaviorFullScreenNone`) for windows that cannot be resized. The four other places that turn on the traffic lights today move into the shared hook.
- **Child windows (from slice 3):** `siril_open_dialog` sets `transient_for` to the main window (`dialogs.c:258`). On macOS the dialog then becomes a child window: Fill and Fn+Ctrl go to the main window, and the dialog is minimized with it. The slice decides, with the developer, whether the dialogs are to be freed from the main window on macOS, and finds out how in GTK 4.24, before anything changes.
- **Test cases:** K1 and K2 in T1–T4, and T6. K4 in Statistics (T2).
- **Diff:** about 30–60 lines, more if the child windows are freed.

`/cw-trial` runs all T cases, T13 to T29 included.

## Run limits

- At most three attempts at fixing the same failure. Then we stop and ask.
- No time limit per slice.
- `/cw-trial` runs each test case once.

## Trial setup

- **Build:** `_build-macos` is set up and ignored by git. Run `ninja -C _build-macos`, then T10. Run the tests outside Claude's sandbox, or all 28 fail (`baseline.md`).
- **Start Siril:** `_build-macos/Siril-dev.app/Contents/MacOS/siril` (bundle id `org.siril.Siril.dev`), with the output to a log outside the repository. Stop an older Siril-dev first, so the trial runs the new build.
- **What Claude can do with Siril in the background:** read and choose menu items (Window, Settings, About, Quit), list windows and take screenshots. Siril's own buttons, fields and keys do not react there, and Fill and Full Screen are grey on every window.
- **Window order (T18, T20):** attach `lldb` to the process and read `[NSApp orderedWindows]` with `title` and `level`. Calling `update_all_window_levels(1)` and `(0)` stands in for switching to and from Siril. Dialogs have level 3 when Siril is active and 0 when it is not.
- **Opening windows from `lldb`:** start Siril with a made-up FITS file as its argument, and stop it with a timed interrupt so it waits in the main loop. Open dialogs through Siril's own actions with `g_action_group_activate_action` on `control_window` (`statistics`, `curves-processing`, `ccd-inspector`, `script-pythonpad`). `nina_light_curve` is turned off without a plate-solved sequence, so open it with `siril_open_dialog`. Minimize with `performMiniaturize:`. After `update_all_window_levels(1)`, call `(0)` again before anything else: Siril is not really active, so the next refresh lowers the dialogs without placing them.
- **Needs the developer with Siril in front:** real clicks, ⌘ and Fn keys, so T1–T9, T11, T12, T16–T20 and T23–T29. T16 and T17 worked on `2220db62e`, but the window levels changed afterwards, so they run again. T8 also covers popup menus opened from a raised dialog, and opening a file with a dialog open shows whether the file window is hidden behind it.
- **K11:** for each changed upstream file in `src/` except the meson files, compare `unifdef -UOS_OSX` of `origin/master` and HEAD. They must be identical.
- **K10:** `macos-build` was lost on `2220db62e` because GitHub had no macOS runner ("not acquired by Runner"). That is the platform, not the code. Run it again with `gh run rerun` if it happens on HEAD.
- **Known warnings at startup:** `gtk-interface-color-scheme`, `gdk_frame_timings_presented()`, and the missing `pyproject.toml`, which comes from running Siril from the build folder.

## Review and CI

- No automated review runs on the pull request: `@claude review` got only a reaction, and the repository has no Claude workflow. Each review round is a new `cw-reviewer` on the whole diff.
- `ci` (Linux without GUI) and `macos-build` (macOS with GUI) run on every push to the pull request. Neither opens a window, so T1–T9, T11, T12, T16–T20 and T23–T29 are checked by hand on a Mac.

## Open questions

1. **⌘F and Fn+F.** Siril's ⌘F hides panels, while macOS's Fn+F and the green button give ordinary full screen. Recommendation: both stay as they are, and T9 checks that they do not break each other.
2. ~~**Shared hook.**~~ Settled 2026-12-05: `window-added` is not enough. See slice 5.
3. **Language.** Settled 2026-12-16 by the ClankerFarm standard: English for everything on GitHub, `notes/` included. `notes/` and `.github/` are left out of the contribution to Siril.

## Plan check

Independent agent, 2026-12-04, against master 53828ab: 2 blockers, 12 should fix and 16 notes.

- Fixed: T5 and T10 are removed. GTK4 Siril does not save window positions (`callbacks.c:3193-3247`), and the configuration file is named `config.<major>.<minor>.ini`.
- Decided by the developer 2026-12-04: ⌘W keeps "close the image" and is not on the list of exemptions.
- Fixed: factual errors. There are four other files, not five, and 74 calls, not 76. The line numbers are corrected.
- Changed after the plan was approved: the repository is on GitHub instead of GitLab. K10 is a macOS job in Actions, and K11 and T15 check `#ifdef`. Slice 0 is removed, and the Actions job is added to slice 2.
- Fixed: added the `GTK_CHECK_VERSION(4, 18, 0)` requirement, the 13 windows made with `gtk_window_new()` (new T4), `-Dcriterion=true` for the test run, the jobs listed by name, slice 0 for the fork, the order of slices 3 and 5, and ⌘F against ⌃⌘F (T9 and open question 1).
- Fixed: T7 and T9 now have expectations that can be checked. T13 and T14 run in `/cw-trial`. The macOS 15 requirement is added.
- Fixed: the unverified assumptions A1–A8 are questions in slice 1 or measurements in slice 2.

## Review

### Fresh review, 2026-12-06, `origin/master...5ca415e76`

No blockers in the code.

- **K3:** the list of open windows was missing. Fixed in `a419cab07`.
- **Dialogs:** non-modal dialogs from `siril_open_dialog` no longer have `transient_for` on macOS, so AppKit places them and GTK does not centre them over the main window. Follows from the decision in slice 5. Stands in the pull request description as an open question.
- **`is_window_menu_shortcut`:** the characters `<`, `>`, `` ` `` and `~` got through whatever other modifiers were held. Fixed 2026-12-16, see finding 5 below.
- **Older GTK:** the monitor is tested only with synthetic keys and older GTK behaviour forced on, never with a real GTK older than 4.24. Stands in the pull request description.
- **Languages:** the added menu items use `_()`, while AppKit's items follow the system language, so the menu can mix languages. Stands in the pull request description.

### Fresh review 2, 2026-12-10, `origin/master...c1d9be080`

No blockers.

- **K11, `src/tests/meson.build`:** the 8 `link_args` lines are outside `if platform_osx`. Refuted as a fault: the `else` branch gives Linux and Windows the old flag, `-Wl,--unresolved-symbols=ignore-all`, and `ci` is green. The exception in K11 now names the whole file.
- **The main window's title (`main.c`):** without a working directory the headerbar shows "Siril", so the comment was wrong. Fixed 2026-12-16, see finding 6 below.
- **`siril_macos_setup_all_windows` has no guard against a second call.** Refuted: its only caller is `siril_app_activate` in `main.c`, and `setup_window` returns at once for a window it has already handled.

### Bug review, 2026-12-16

Bug review: high at a420becf1, 8 findings

1. **`dialogs.c`, non-modal dialogs fall behind the main window on a click in the image.** Fixed 2026-12-17: they are raised by window level while Siril is active. Checked in T18 and T20.
2. **`macos_windows.c`, fixed-size dialogs opened from full screen may land on another Space.** Refuted by a run: the developer did T16 on `2220db62e`, and both dialogs opened over the full-screen window. Runs again in the trial, since the window level changed afterwards.
3. **`macos_windows.c`, GTK may raise a modal dialog when the user switches apps.** Refuted by a run: the developer did T17 on `2220db62e`, and the dialog did not come forward. The reason for the doubt: `select_key_in_idle_cb` in GTK 4.24.2 (`gdk/macos/gdkmacosdisplay.c`) picks the first mapped window without `NSWindowStyleMaskMiniaturizable`, which the hook removes from modal windows.
4. **`dialogs.c`, `edge_dialog` and `nina_light_curve` were still child windows**, since their parent is set in `callbacks.c:2763` and `nina_light_curve.c:76`. Fixed: `siril_open_dialog` clears the parent of non-modal dialogs on macOS. Checked in T19.
5. **`OS_utils.c`, the window-cycling exemption ignored modifiers.** Fixed: only ⌘ for `<` and `` ` ``, and only ⇧⌘ for `>` and `~`.
6. **`main.c`, the comment on the window title was not always true.** Fixed.
7. **`OS_utils.c`, the comment on `siril_macos_fix_keyboard_shortcuts` stood above another function.** Fixed.
8. **`macos-build.yml` had Norwegian comments and step names.** Fixed.

### Review of the window-order fixes, 2026-12-16

`cw-reviewer` on the uncommitted diff. No blockers.

- **A file window opened from a modal dialog got a lower level than its parent.** Fixed: it gets the level of the parent.
- **The Python editor is raised, since `python_gui.c:2467` gives it a parent.** Refuted: `on_python_window_show` clears the parent each time it is shown (`python_gui.c:2960`), and the trial measured level 0 with no parent.
- **The refresh after a window comes back from the Dock could run before GTK attaches it.** Fixed: it waits until GTK is done.
- **`g_idle_add_once` needs GLib 2.74, and `meson.build` asks for 2.56.** Not changed: the file is only used on macOS, and the GUI needs GTK 4.12, which needs a newer GLib than that. The exact GLib version is not checked.

### Review of the full-screen fix, 2026-12-16

`cw-reviewer` on the uncommitted diff. No blockers.

- **The Python editor and plot windows still open as their own full-screen windows.** Intended: they are separate windows (decided 2026-12-17). Not tested.
- **A dialog that is itself in full screen and opens another dialog that is not its child is not covered.** Not fixed: the code only looks at the main window. Rare, and stands under *For later* in `trial.md`.
- **The override of `addChildWindow:ordered:` could fail without a message in another GTK version.** Fixed: it gives a warning. It is only tested with GTK 4.24.2.

### Slice review of the three faults, 2026-12-22

`cw-reviewer` on the uncommitted diff. One blocker and one major, both cases that were not shown.

- **A dialog that is open when the main window enters full screen, then closed and opened again.** Run with a script, for Statistics and Preferences: both open on top of the full-screen window, and the Space does not change.
- **The popup level was checked for one menu only.** Run with real clicks with Curves open: the dropdown in Curves opens on top of it, that dropdown and the Tools menu close on a click outside, no window disappears, and a tooltip in the main window shows.
- **A redraw no longer sets `dialog_is_opened` again on macOS.** Not changed: the flag is still set when the inspector is opened. Before, closing any other dialog also cleared it while the inspector was open, until the next redraw of the image.
- **The open inspector should still follow the image.** Run with real clicks: with AutoStretch chosen, all nine panels change with the image.

Second review, 2026-12-22. No blockers. The fix below came after it, so `/cw-review` reads it for the first time.

- **An open dialog could follow the user to another Space.** Confirmed by a run: after a switch to TextEdit and back, Statistics was on the desktop and the main window in full screen. Fixed: `MoveToActiveSpace` is set only while the dialog is hidden (`on_shown` and `on_window_unmap` in `macos_windows.c`).
- **Minimized dialogs count as hidden.** Intended, and run: a dialog minimized on the desktop is restored on top of the full-screen window.
- **`dialog_is_opened`:** answered above.
- **The note on fault 3 did not say which dialogs were reused.** Fixed.

### Slice review of the two ⌘Q faults, 2026-12-22

`cw-reviewer` on the uncommitted diff, twice. No blockers or majors, one minor each time.

- **A minimized window was still used when no other window was active.** Fixed: `siril_get_active_window` skips minimized windows, and the callers use the main window. The real clicks were run again after this change.
- **The new comment was not true for `save_dialog.c:275-277`,** which takes the main window first. Fixed: only the comment changed after the runs.
- **A question opened from a dialog on the desktop while the main window is in full screen** takes a new path, and the code does not show which Space it opens in. Not run, goes to the trial.

### Whole-change review, 2026-12-22, `origin/master...1d107725c`

`cw-reviewer` on the whole diff. No blockers or majors, one minor. The bug review was not run again: no numbered slice came after it.

- **No case covers the native file panel next to a raised dialog.** Confirmed as a fault. GTK 4.24.2 opens the panel as a sheet on its parent (`gtkfilechoosernativequartz.c:398-400`), and `python_gui.c:2871` and `:2922` use the main window as the parent. In a small AppKit test app the sheet got level 0 and was behind a window at level 3. Fixed: `update_sheet_level` in `macos_windows.c`, renamed `update_sheet_levels` when the trial found that a question from the panel needs the same. In the test app the same calls put the sheet in front while the app is active, and under the other app's window but above its parent when it is not. New case T23.

### Second whole-change review, 2026-12-22, `origin/master...a5943e9ba`

`cw-reviewer` on the whole diff. No blockers, one major and one minor. The bug review was not run again: no numbered slice came after it.

- **K10 and T14 are not shown for the final code.** Holds: `ci` and `macos-build` were still running on `a5943e9ba` when this was written. The fix below needs a new push anyway, so the result is read back for that commit before the merge.
- **A dialog is not placed when the main window is minimized and Siril loses focus.** Confirmed as a fault. In a small AppKit test app two windows lowered from level 3 with `setLevel:` alone were first and second of the 8 windows on screen, in front of the other applications. With `orderBack:` they were the last two, in the same order. Fixed in `macos_windows.c`. New case T24.

### Bug hunt, 2026-12-22, `origin/master...b6d437af1`

Four agents, asked for by the developer: window levels, full screen and lifetime, the rest of Siril, and keyboard, menu and build. The seven faults that hold are in *Done*. The rest:

- **A dialog may cover another application when the main window is on another Space.** Refuted by a run: with the main window in full screen and Statistics on the desktop, the other application was in front.
- **A question from a script editor in full screen may open in its own Space.** Refuted by a run: it opened over the editor, in the same Space.
- **A dialog hidden while minimized may keep the wrong size.** Refuted by a run: Curves came back with the same size, and GTK's minimized state was cleared.
- **⌘H with the quit dialog open.** Run: Siril stays hidden.
- **Older GTK has no Window menu.** GTK's `NEWS` lists it under 4.19.2, so with 4.12 to 4.18 the three items and ⌘M are missing, as in `origin/master`. Belongs in the pull request description.
- **Statistics is behind the main window while a list is open and another application is active.** Not changed: the same as was accepted for the quit dialog on 2026-12-22.

`cw-reviewer` on the uncommitted fixes: two majors and one minor.

- **The fix turned on the minimize button of the file browser.** Fixed: the button is changed only together with modal. Run: it is off at the first and second opening, and ⌘M does nothing.
- **RGB composition had no guard.** Fixed, and run: no question about closing the image.
- **The plate solver and the colour calibrations fill in their fields before the dialog comes back.** Fixed. Run for all four: the dialog is restored without being hidden. That typed values are kept follows from the early return, and is checked in T25.

### Third whole-change review, 2026-12-23, `origin/master...3a986b27a`

`cw-reviewer` on the whole diff. No blockers, one major. The bug review was not run again: no numbered slice came after it.

- **K10 and T14 are not shown for the final code.** The notes were out of date, not the code. Read back from GitHub: `ci` and `macos-build` are green on `f01255778` (28 OK, 0 failed), which has the same code as `fae5d59ae` and `3a986b27a`; only notes differ. `trial.md` is corrected. K10 asks for the last commit, so the result is read back again before the merge.
