# Skive 2: lokalt bygg av Siril og utgangstilstanden

**Dato:** 2026-12-05. **Maskin:** macOS 27.2.1, norsk ISO-tastatur. **Kode:** `0001-macos-vindustyring`,
som er Siril `master` (53828ab) pluss commiten som lenker testene på macOS (915f569c4). Ingen
endringer i `src/`.

## Byggeoppskrift

Alt Siril trenger, unntatt libxisf, finnes i Homebrew. Pakkene er de samme som i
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

Avvik fra en vanlig Linux-oppskrift, alle uten endringer i koden:

- **libxisf** finnes ikke i Homebrew. Siril bygges med `-DlibXISF=false`, altså uten XISF-støtte.
- **libomp** er keg-only. `meson.build:397` legger til `-lomp` og `-fopenmp` på macOS, men ingen sti.
  Uten `CFLAGS` og `LDFLAGS` finner bygget ikke `omp.h`.
- **`<cairo/cairo-svg.h>`** (`siril_plot.c:25`) blir ikke funnet uten `-I$(brew --prefix)/include`,
  fordi pkg-config bare gir `.../include/cairo`.
- **libcurl** kommer fra macOS sin SDK (8.7.1), ikke fra Homebrew.

Bygget tok 1 min 27 s fra tom mappe. Det kom 51 advarsler fra kompilatoren og ingen feil.

## Versjoner

GTK 4.24.2 (kravet er 4.18 eller nyere for `use_native_controls`), GLib 2.90.2,
gtksourceview 5.22.0, criterion 2.5.0, libomp 23.1.7, OpenCV 5.1.0.

## T10: Siril sitt eget testløp

28 tester, 28 OK og 0 feil. Inne i Claude sin sandkasse feiler alle 28 etter 0,3 s, fordi
Criterion ikke får starte meldingsserveren sin (`Operation not permitted`) og OpenMP ikke får
skrive i `/tmp`. Det er sandkassen, ikke Siril.

## T1–T4, T11 og T12 før endringen

Sjekket for hånd av utvikleren.

| | Hovedvindu (T1) | Statistikk (T2) | Python-editor (T3) | Plottvindu (T4) |
|---|---|---|---|---|
| K1 ekte trafikklys | ja | ja | ja | ja |
| K2 meny på grønn knapp | ja | ja | – | – |
| K3 Window-meny | se under | se under | se under | se under |
| K4 Fn+Ctrl+F og C | ja | ja | ja | ja |
| K4 Fn+Ctrl+piltast og R | **nei** | **nei** | **nei** | **nei** |
| K5 ⌘M | nei | nei | | |
| K6 ⌘< | nei | nei | | |
| K7 Fn+F | ja | ja | | |
| K8 ⌘W | ja, lukker bildet | nei, ingenting skjer | | |
| K9 (T11) | ja, ⌘O og ⌘F | – | ja, ⌘Z og ⌘Y | – |
| T12 egen menylinje | | | ja: File, Edit, Script, Preferences, Help | |

**Window-menyen finnes allerede**, slik spike-en viste for en app uten menylinje. Den har Fill
(Fn+Ctrl+F), Center (Fn+Ctrl+C), Enter Full Screen (Fn+F), Move & Resize, Full Screen Tile, Remove
Window from Set og macOS sine valg for faner (grå). **Minimize, Zoom og Bring All to Front
mangler**, og derfor virker ikke ⌘M. Det er det skive 3 legger til. Menylinja har bare `siril`,
`Edit` og `Window`.

**Nytt funn, avvik fra spike-en:** Fn+Ctrl+piltast og Fn+Ctrl+R virker ikke i noe Siril-vindu,
men de virket i testappen. Fn+Ctrl+F og C virker. Siril har egne snarveier på `<Primary>Left`,
`Right`, `Up` og `Down` (roter og speil) og `<Primary>r` (`callbacks.c:2092-2097`), og
Python-editoren bruker `<Primary>r` (`python_gui.c:504`). Det er en mulig forklaring, men den er
ikke sjekket. Det må måles i skive 4 sammen med ⌘-fangeren, før K4 kan bli grønn.

**⌘<, K6:** virker ikke i dag. Med GTK 4.24 gjør fangeren ingenting (spike-en), så noe annet
stopper tasten. Det måles også i skive 4.

**⌘O, ⌘W og ⌘F** virker i Siril med fangeren som den er i dag. Med GTK 4.24 får GTK tastene selv.

## K10

`macos-build` er grønn på `d398bbdeb` i utkast-PR #3 i `ClankerFarm/siril`. Den kjører på `macos-15`, med 28 OK, 0 feil og 5 min 12 s. Jobben `ci` (Linux uten GUI) er også grønn.
