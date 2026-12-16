# Slice 2: local build of Siril and the baseline

**Date:** 2026-12-05. **Machine:** macOS 27.2.1, Norwegian ISO keyboard. **Code:**
`0001-macos-vindustyring`, which is Siril `master` (53828ab) plus the commit that links the tests on
macOS (915f569c4). No changes to the application code.

## Build recipe

Everything Siril needs, except libxisf, is in Homebrew. The packages are the same as in
`.github/workflows/macos-build.yml`:

```bash
brew install meson ninja pkgconf cmake libomp glib gtk4 gtksourceview5 cairo pango gdk-pixbuf gsl little-cms2 wcslib fftw cfitsio opencv exiv2 libraw libtiff jpeg-turbo jpeg-xl libpng libheif ffms2 ffmpeg libgit2 criterion
```

```bash
git submodule update --init subprojects/librtprocess subprojects/yyjson
```

```bash
OMP=$(brew --prefix libomp) HB=$(brew --prefix) && CFLAGS="-I$OMP/include -I$HB/include" CXXFLAGS="-I$OMP/include -I$HB/include" LDFLAGS="-L$OMP/lib -L$HB/lib" meson setup _build-macos -Dcriterion=true -DlibXISF=false
```

```bash
ninja -C _build-macos && meson test -C _build-macos --no-suite perfs --print-errorlogs
```

```bash
_build-macos/src/siril
```

Differences from a normal Linux recipe, all without changes to the code:

- **libxisf** is not in Homebrew. Siril is built with `-DlibXISF=false`, so without XISF support.
- **libomp** is keg-only. `meson.build:397` adds `-lomp` and `-fopenmp` on macOS, but no path.
  Without `CFLAGS` and `LDFLAGS` the build does not find `omp.h`.
- **`<cairo/cairo-svg.h>`** (`siril_plot.c:25`) is not found without `-I$(brew --prefix)/include`,
  because pkg-config only gives `.../include/cairo`.
- **libcurl** comes from the macOS SDK (8.7.1), not from Homebrew.

The build took 1 min 27 s from an empty folder, with 51 compiler warnings and no errors.

## Versions

GTK 4.24.2 (`use_native_controls` needs 4.18 or newer), GLib 2.90.2, gtksourceview 5.22.0,
criterion 2.5.0, libomp 23.1.7, OpenCV 5.1.0.

## T10: Siril's own test run

28 tests, 28 OK and 0 failed. Inside Claude's sandbox all 28 fail after 0.3 s, because Criterion may
not start its message server (`Operation not permitted`) and OpenMP may not write to `/tmp`. That is
the sandbox, not Siril.

## T1–T4, T11 and T12 before the change

Checked by hand by the developer.

| | Main window (T1) | Statistics (T2) | Python editor (T3) | Plot window (T4) |
|---|---|---|---|---|
| K1 native traffic lights | yes | yes | yes | yes |
| K2 menu on the green button | yes | yes | – | – |
| K3 Window menu | see below | see below | see below | see below |
| K4 Fn+Ctrl+F and C | yes | yes | yes | yes |
| K4 Fn+Ctrl+arrow and R | **no** | **no** | **no** | **no** |
| K5 ⌘M | no | no | | |
| K6 ⌘< | no | no | | |
| K7 Fn+F | yes | yes | | |
| K8 ⌘W | yes, closes the image | no, nothing happens | | |
| K9 (T11) | yes, ⌘O and ⌘F | – | yes, ⌘Z and ⌘Y | – |
| T12 own menu bar | | | yes: File, Edit, Script, Preferences, Help | |

**The Window menu already exists**, as the spike showed for an app without a menu bar. It has Fill
(Fn+Ctrl+F), Center (Fn+Ctrl+C), Enter Full Screen (Fn+F), Move & Resize, Full Screen Tile, Remove
Window from Set and macOS's items for tabs (grey). **Minimize, Zoom and Bring All to Front are
missing**, and that is why ⌘M does not work. Slice 3 adds them. The menu bar has only `siril`, `Edit`
and `Window`.

**New finding, different from the spike:** Fn+Ctrl+arrow and Fn+Ctrl+R work in no Siril window, but
they worked in the test app. Fn+Ctrl+F and C work. Siril has its own shortcuts on `<Primary>Left`,
`Right`, `Up` and `Down` (rotate and mirror) and `<Primary>r` (`callbacks.c:2092-2097`), and the Python
editor uses `<Primary>r` (`python_gui.c:504`). That is a possible explanation, not a checked one. It
must be measured in slice 4 together with the ⌘-key monitor, before K4 can be met.

**⌘<, K6:** does not work today. With GTK 4.24 the monitor does nothing (the spike), so something else
stops the key. That is also measured in slice 4.

**⌘O, ⌘W and ⌘F** work in Siril with the monitor as it is today. With GTK 4.24, GTK gets the keys itself.

## K10

`macos-build` is green on `d398bbdeb` in draft PR #3 in `ClankerFarm/siril`. It runs on `macos-15`,
with 28 OK, 0 failed, in 5 min 12 s. The job `ci` (Linux without GUI) is also green.
