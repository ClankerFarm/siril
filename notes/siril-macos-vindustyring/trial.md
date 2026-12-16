# Trial: native window management on macOS

**Commit:** `a419cab07`. **Date:** 2026-12-06. **Machine:** macOS 27.2.1, GTK 4.24.2, Norwegian ISO
keyboard. **Compared with:** the previous trial on `569553cd9` (2026-12-05, see the git history) and
the baseline in `baseline.md`.

**This trial does not hold for later commits:** the fixes after the bug review on 2026-12-16 change
code in `src/`. A new `/cw-trial` is needed.

Test data: no image files are needed. Output and logs are outside the repository. Between the previous
trial and this one only `src/main.c` changed: four lines that give the main window the title "Siril"
on macOS.

## Results

"Claude" means run by Claude in this trial, in Siril-dev with background control. "Developer" means
checked by hand by the developer.

| Case | Previous trial (`569553cd9`) | Now (`a419cab07`) | Source |
|---|---|---|---|
| T10/T13 test run | 28 OK, 0 failed | **28 OK, 0 failed** | Claude, local build |
| T15/K11 `#ifdef OS_OSX` | OK with agreed exceptions | **OK, same exceptions**; the four new lines in `main.c` are in the `OS_OSX` block | Claude, script |
| T14/K10 `macos-build` | green | **green on `a419cab07`**: 28 OK, 0 failed, 8 min; `ci` (Linux) also green, 28 OK | GitHub Actions, draft PR #3 |
| T1 K1 main window | yes | **yes**, and the headerbar shows "Siril-1.5.0" and the folder as before | Claude |
| T1 K3 menu items | all present | **all present** | Claude |
| K3 window list, main window only | **no** | **yes**: "Siril" | Claude |
| K3 list with Preferences open | – | **yes**: "Preferences" and "Siril" | Claude |
| K3 choose a window in the list | – | **yes**: a minimized Preferences comes back and becomes the main window | Claude |
| K5 Minimize on a dialog | yes (developer) | **yes**: only Preferences is minimized, the main window becomes the main window | Claude |
| K1 Preferences | – | **yes**: Close, Minimize, Zoom | Claude |
| T6 fixed-size dialog (Preferences, `resizable=0`) | yes (developer, slice 5) | **yes**: the green button is Zoom, not Full Screen, and Fill and Enter Full Screen are grey with Siril in front | Claude and developer |
| T2–T5, T7–T9, T11, T12, K2, K4, K6–K8 | yes (developer, manual check 2026-12-06) | not run again, except ⌘< around three windows; only the main window's title changed | developer |

## Manual check

2026-12-06, the developer on `a419cab07`: with Siril in front, Fill and Full Screen are grey on
Preferences and work on the main window (T6 settled). Choosing "Siril" in the Window menu with
Preferences in front works. ⌘< goes around the main window, Statistics and Preferences, and all three
are in the Window menu.

## What the trial found

- K3 is met: the list of open windows shows the main window and the dialogs, and it can switch window
  and bring back a minimized one.
- No regression: the test run, the `#ifdef` requirement, the traffic lights and the headerbar are as in
  the previous trial.
- Once, "Siril" did not become the main window when chosen in the list with Preferences in front. Siril
  is never the active app under background control. The manual check settled it: it works with Siril in
  front.
- The warnings in the terminal are `Gtk-WARNING: Use GtkSettings:gtk-interface-color-scheme instead`,
  from Siril's own code (`callbacks.c:270`, `gtk-application-prefer-dark-theme`), and
  `Gdk-WARNING: gdk_frame_timings_presented() called on skipped frame` at startup. The second one has
  not been compared with `master`. The `GtkGizmo` warning from the previous trial did not come.

## For later

- The `gtk-interface-color-scheme` warning in `callbacks.c`: its own issue for Siril, not this branch.
- The pointer over the divider between the image and the side panel (from `learning.md`, its own issue).
- The other calls to `gtk_window_set_transient_for` outside `siril_open_dialog` still make child windows
  (slice 5).
