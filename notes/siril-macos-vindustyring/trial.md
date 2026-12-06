# Trial: native vindustyring på macOS

**Commit:** `569553cd9` (skive 5 er siste kode-commit). **Dato:** 2026-12-05. **Maskin:** macOS 27.2.1,
GTK 4.24.2, norsk ISO-tastatur. **Utgangstilstand:** `baseline.md` (skive 2, kode = `master` 53828ab
pluss testlenkingen).

Testdata: ingen bildefiler trengs. Utdata og logger ligger utenfor repoet, i Claude sin scratchpad.

## Resultater

«Claude» betyr kjørt av Claude i denne trialen. «Utvikler, skive N» betyr sjekket for hånd av
utvikleren på en tidligere commit med samme kode for det punktet. «Åpen» betyr ikke kjørt på
denne commiten, og står i den manuelle sjekken under.

| Tilfelle | Utgangstilstand | Nå | Kilde |
|---|---|---|---|
| T10/T13 testløpet | 28 OK, 0 feil | **28 OK, 0 feil** | Claude, lokalt bygg av `569553cd9` |
| T15/K11 `#ifdef OS_OSX` | – | **OK med de avtalte unntakene** | Claude, skript over `git diff master...HEAD -- src` |
| T14/K10 `macos-build` | grønn på d398bbdeb | **grønn på `569553cd9`**: 28 OK, 0 feil, 8 min; `ci` også grønn | GitHub Actions, utkast-PR #3 |
| T1 K1 hovedvindu | ja | **ja**: AppKit-knappene Close, Minimize, FullScreen | Claude |
| T1 K3 menyvalg | mangler Minimize, Zoom, Bring All to Front | **alle finnes** | Claude (`Window`-menyen lest via tilgjengelighet) |
| T1 K3 liste over vinduer | – | **nei**: hovedvinduet står ikke i lista | Claude, bekrefter funnet fra skive 5 |
| T1 K5 Minimize | nei | **ja** via menyen; ⌘M med ekte tast i skive 4 | Claude / utvikler, skive 4 |
| T1, T2 K4 Fn+Ctrl | F og C ja, pil og R nei | alle ja | utvikler, skive 4 |
| T1, T2 K6 ⌘< | nei | ja | utvikler, skive 4 |
| T2 K1, K2, Fill treffer Statistikk | ja (barnevindu) | ja, eget vindu | utvikler og Claude, skive 5 |
| T3 Python-editor K1, K3, K4 | K1 og K4 F/C ja | K1 ja (skive 5), K4 ikke sjekket | **åpen** |
| T4 plottvindu K1, K3, K4 | K1 og K4 F/C ja | K1 ja (skive 5), K3 og K4 ikke sjekket | **åpen** |
| T5 ⌘< rundt tre vinduer | – | ikke kjørt | **åpen** |
| T6 fast dialog | – | ja | utvikler, skive 5 |
| T7 ⌘M på avslutt-dialog | – | ja, etter rettelse | utvikler, skive 5 |
| T8 Fn+Ctrl+F med popup åpen | – | ikke kjørt | **åpen** |
| T9 ⌘F og Fn+F | – | ikke kjørt | **åpen** |
| T11 ⌘O, ⌘F, ⌘Z, ⌘Y | ja | ikke kjørt på nytt | **åpen** |
| T12 egen menylinje i Python-editor | ja | ikke kjørt på nytt | **åpen** |
| K7 Fn+F, K8 ⌘W | ja / ja, nei i Statistikk | ikke kjørt på nytt | **åpen** |

**K11 i detalj.** Alle 62 nye linjer i `OS_utils.c`, `OS_utils.h`, `dialogs.c` og `main.c` ligger bak
`OS_OSX`. Utenfor ligger bare det som ble godtatt i skive 5: lisenshodet og `#include` i
`macos_windows.c`, lisenshodet, include-vakten og `#include <config.h>` i `macos_windows.h`, og
linja `'macos_windows.c'` i `src/meson.build`. I tillegg kommer `src/tests/meson.build` fra
commiten som lenker testene på macOS (915f569c4): den er styrt av `if platform_osx`, og på
Linux og Windows er flagget det samme som før (`-Wl,--unresolved-symbols=ignore-all`).

**Terminalen.** I kjøringen kom ingen `Gdk-CRITICAL gdk_surface_thaw_updates` eller
`GLib-GIO-CRITICAL g_task_return_int`, som skive 3 meldte. Det kom én
`Gtk-WARNING: Trying to snapshot GtkGizmo … without a current allocation` ved oppstart. Den er
ikke sammenlignet med `master`, og står for senere. Advarselen om Python-modulen
(`pyproject.toml`) kommer av at Siril kjøres fra byggemappen, ikke av koden.

## Manuell sjekk

2026-12-06: utvikleren gikk gjennom den manuelle sjekken på `569553cd9` og meldte at alt
fungerte. Det gjelder tilfellene merket **åpen** over: T3, T4, T5, T8, T9, T11, T12, K7 og K8.

## Hva trialen fant

- Testløpet og `#ifdef`-kravet holder på siste commit. Ingen regresjon mot utgangstilstanden.
- Window-menyen har nå alle macOS sine valg, og Minimize virker på hovedvinduet.
- **Window-menyen viser ingen liste over åpne vinduer**, heller ikke hovedvinduet, når bare det
  er åpent. Det bryter med siste del av K3. Årsaken er ikke funnet. En mulig forklaring er at
  GTK sine vinduer ikke er registrert med `NSApp addWindowsItem:` eller har
  `excludedFromWindowsMenu` satt. Det må enten rettes i en egen skive eller tas ut av K3 etter
  avtale med utvikleren.
- Siril viser `commit e5a70fee9` i velkomstbildet, men binærfilen har koden fra `569553cd9`
  (`ninja` hadde ingenting å gjøre, og `siril_macos_setup_all_windows` finnes i binærfilen).
  Versjonsstrengen settes når `meson setup` kjøres, ikke ved hver commit. Ikke en feil i koden.
- Siril sine egne felt og taster tar ikke imot input fra bakgrunnsstyring, som i skive 3. Derfor
  er alle tastetilfellene igjen for utvikleren.

## For senere

- Lista over åpne vinduer i Window-menyen (K3), se over.
- `Gtk-WARNING` om `GtkGizmo` ved oppstart: sjekk om den også kommer på `master`.
- Musepekeren over skillet mellom bildet og sidepanelet (fra `learning.md`, egen sak).
- De 28 andre kallene til `gtk_window_set_transient_for` gjør fortsatt vinduene til barnevinduer
  (skive 5).
