# Slice 1: test with a small GTK4 app

**Date:** 2026-12-05. **Machine:** macOS 27.2.1, Norwegian ISO keyboard. **GTK:** 4.24.2 from Homebrew.

The test app (about 200 lines of Objective-C and C) was in a scratch folder and is not in the
repository. It opened four windows the way Siril makes them:

- **A:** `GtkApplicationWindow` attached to the app, with a headerbar and `use_native_controls`
- **B:** `GtkWindow` from GtkBuilder, without `set_application` and without a headerbar
- **C:** `gtk_window_new()` with a headerbar and `use_native_controls`
- **D:** `gtk_window_new()` with `resizable = FALSE` (for T6)

Choices at startup: a Window menu from `gtk_application_set_menubar`, our own menu in Objective-C, no
menu, or our items merged into `NSApp.windowsMenu` (`merge`). ⌘-key monitor: none, an exact copy of
Siril's, or Siril's monitor that also recognises GTK 4.24's view, with or without exemptions.
The app logged every key from a local `NSEvent` monitor and from a `GtkEventControllerKey` on each
window, and wrote a report on every `NSWindow` and the whole menu bar.

The developer checked everything in the table by hand. The log was read along the way.

## Answers to the questions in slice 1

1. **The green-button menu (K2):** Yes. Hold the pointer over the green button in A, B and C, and
   macOS's menu with Fill, Center, Move & Resize and Full Screen appears.
2. **A window without a headerbar:** B got macOS's own traffic lights and no GTK buttons. `styleMask`
   is `0xf` for B and `0x800f` for A and C, which also have `fullSizeContentView`. **A window does
   not need a headerbar to get native buttons.** `use_native_controls` only matters for windows that
   already have a headerbar, so that GTK does not draw its own buttons in it.
3. **Window menu:**
   - When the app sets no menu bar, as in Siril today, GTK makes `NSApp.windowsMenu`. macOS fills it
     with Fill (Fn+Ctrl+F), Center (Fn+Ctrl+C), Enter Full Screen (Fn+F), Move & Resize, Full Screen
     Tile and a list of **all** windows, also B, C and D, which are not attached to the app. Minimize
     and Zoom are missing.
   - With `gtk_application_set_menubar` and a submenu named "Window" we get only our own items. macOS
     adds nothing.
   - A new `NSMenu` set with `[NSApp setWindowsMenu:]` gives **two** Window menus, ours and GTK's.
   - **What works:** insert Minimize (⌘M), Zoom and Bring All to Front into the `NSApp.windowsMenu`
     GTK has already made. That gives one menu, and macOS itself adds Minimize All, Zoom All and
     Arrange in Front as the items shown with ⌥. The menu exists when `activate` runs.
     **Objective-C is needed, but only about 10 lines.**
4. **Fn+Ctrl+F and ⌘M:** Fn+Ctrl+F, C, R and the arrow keys work in A, B and C without changes. ⌘M
   works only once Minimize is in the Window menu.
5. **Siril's ⌘-key monitor:**
   - **With GTK 4.24 the monitor does nothing.** The content view is named `GtkMacosContentView`, so
     the test `hasPrefix:@"Gdk"` is never true. GTK still gets the ⌘ keys itself, with
     `GDK_META_MASK` (`mods=0x10000000` in the log), and the key *also* goes on to the macOS menu. ⌘M
     minimized and ⌘< switched windows with an exact copy of Siril's monitor.
   - When the monitor does fire, as with an older GTK where the view was named `Gdk…`, it stops ⌘M and
     ⌘<. Fn+F gets through, because it has no ⌘.
   - With exemptions for ⌘M and ⌘< both worked again. ⌘W still reached GTK
     (`mods=0x10000000` in window A), as Siril's "close image" needs.
6. **`window-added`:** Fires only for A. B, C and D give no signal. **Another hook is needed** for
   traffic lights and style. The Window-menu items and the window list need no hook, because macOS
   includes all windows by itself.

## Test cases

| Case | A | B | C | D | Note |
|---|---|---|---|---|---|
| K1 native traffic lights, no GTK buttons | yes | yes | yes | yes | |
| K2 menu on the green button | yes | yes | yes | – | |
| K3 Window menu with items and window list | yes | yes | yes | yes | with `merge` |
| K4 Fn+Ctrl+F/C/R/arrows | yes | yes | yes | no | D: see T6 |
| K5 ⌘M | yes | yes | – | – | when Minimize is in the menu |
| K6 switch window | yes | | | | the key is **⌘<** on a Norwegian keyboard, not ⌘` |
| K7 full screen | yes | | | | the key is **Fn+F**, not ⌃⌘F |
| T6 Fn+Ctrl+F on D | | | | yes | nothing happens, Fill is grey, no GTK warning |

For ⌘M, ⌘< and ⌘W the table means the keys without Siril's monitor, or with the list of exemptions.

**Found in T6:** D can still go to full screen, from the green button or with Fn+F. Afterwards D stays
as large as the screen. `collectionBehavior` has `FullScreenPrimary` also for windows that cannot be
resized. That is a real bug for fixed-size dialogs in Siril.

**⌘W (K8):** GTK does not close a window on ⌘W by itself. By K8, nothing then happens in the
Statistics dialog.

## Recommendation: go on, with these changes to the plan

The developer must approve the changes before they go into the plan.

1. **K7 and T9:** ⌃⌘F becomes **Fn+F**, which is macOS's shortcut and stands in the built-in menu.
2. **K6 and T5:** ⌘` becomes "macOS's shortcut for *Move focus to next window*". It is ⌘< on a
   Norwegian keyboard. The exemptions in the monitor should not recognise the character, since the key
   varies with the keyboard. One proposal is to let through everything with a `keyEquivalent` in
   `NSApp.windowsMenu`, plus ⌘< and ⌘`.
3. **Slice 3 gets smaller:** no `gtk_application_set_menubar`. Insert Minimize, Zoom and Bring All to
   Front into `NSApp.windowsMenu` with Objective-C in `OS_utils.c`, and call it from `main.c`.
4. **Slice 4 changes content:** slice 2 must measure whether Siril's ⌘ shortcuts (⌘O, ⌘W, ⌘F) work
   with GTK 4.24, where the monitor does not fire. If they do, the monitor only needs a list of
   exemptions for older GTK, or a version check. The exemptions work either way.
5. **Slice 5:** `window-added` is not enough. The hook must be `siril_open_dialog` plus the
   `gtk_window_new()` places, or a global `notify::realized` or `NSWindowDidBecomeKeyNotification` in
   Objective-C. Windows without a headerbar need nothing to get native buttons. Slice 5 should also
   turn off full screen (`NSWindowCollectionBehaviorFullScreenNone`) for windows that cannot be resized.
6. The new hook and the full-screen bug for fixed-size windows should go into T6.
