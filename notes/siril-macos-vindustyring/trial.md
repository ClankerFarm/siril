# Trial: native vindustyring på macOS

**Commit:** `a419cab07` (bug-skiva for K3 er siste kode-commit). **Dato:** 2026-12-06. **Maskin:**
macOS 27.2.1, GTK 4.24.2, norsk ISO-tastatur. **Sammenlignet med:** forrige trial på `569553cd9`
(2026-12-05, se git-historikken) og utgangstilstanden i `baseline.md`.

Testdata: ingen bildefiler trengs. Utdata og logger ligger utenfor repoet, i Claude sin scratchpad.
Mellom forrige trial og denne er bare `src/main.c` endret: fire linjer som gir hovedvinduet tittelen
«Siril» på macOS.

## Resultater

«Claude» betyr kjørt av Claude i denne trialen, i Siril-dev med bakgrunnsstyring. «Utvikler» betyr
sjekket for hånd av utvikleren. Den manuelle sjekken etter forrige trial gikk på kode uten
rettelsen, men den rører bare tittelen på hovedvinduet.

| Tilfelle | Forrige trial (`569553cd9`) | Nå (`a419cab07`) | Kilde |
|---|---|---|---|
| T10/T13 testløpet | 28 OK, 0 feil | **28 OK, 0 feil** | Claude, lokalt bygg |
| T15/K11 `#ifdef OS_OSX` | OK med avtalte unntak | **OK, samme unntak**; de fire nye linjene i `main.c` ligger i `OS_OSX`-blokken | Claude, skript |
| T14/K10 `macos-build` | grønn | **grønn på `a419cab07`**: 28 OK, 0 feil, 8 min; `ci` (Linux) også grønn, 28 OK | GitHub Actions, utkast-PR #3 |
| T1 K1 hovedvindu | ja | **ja**, og headerbaren viser «Siril-1.5.0» og mappen som før | Claude |
| T1 K3 menyvalg | alle finnes | **alle finnes** | Claude |
| K3 liste over vinduer, bare hovedvinduet | **nei** | **ja**: «Siril» | Claude |
| K3 liste med Preferences åpen | – | **ja**: «Preferences» og «Siril» | Claude |
| K3 velg et vindu i lista | – | **ja**: et minimert Preferences kommer tilbake og blir hovedvindu | Claude |
| K5 Minimize på en dialog | ja (utvikler) | **ja**: bare Preferences minimeres, hovedvinduet blir hovedvindu | Claude |
| K1 Preferences | – | **ja**: Close, Minimize, Zoom | Claude |
| T6 fast dialog (Preferences, `resizable=0`) | ja (utvikler, skive 5) | grønn knapp er Zoom, ikke Full Screen. Fill og Enter Full Screen er grå, men **uavklart**: Fill er også grå på hovedvinduet når Siril ligger i bakgrunnen | Claude, delvis |
| T2–T5, T7–T9, T11, T12, K2, K4, K6–K8 | ja (utvikler, manuell sjekk 2026-12-06) | ikke kjørt på nytt; rettelsen rører ikke disse | **manuell sjekk** |

## Manuell sjekk

2026-12-06, utvikleren på `a419cab07`: med Siril foran er Fill og Full Screen grå på Preferences
og virker på hovedvinduet (T6 avklart). Å velge «Siril» i Window-menyen med Preferences foran
virker. ⌘< går rundt hovedvinduet, Statistikk og Preferences, og alle tre står i Window-menyen.

## Hva trialen fant

- K3 er nå oppfylt: lista over åpne vinduer viser hovedvinduet og dialogene, og den virker til å
  bytte vindu og hente fram et minimert vindu.
- Ingen regresjon: testløpet, `#ifdef`-kravet, trafikklysene og headerbaren er som i forrige trial.
- Én gang ble ikke «Siril» hovedvindu da det ble valgt i lista mens Preferences var foran. Andre
  ganger virket det. Med bakgrunnsstyring er Siril aldri den aktive appen, så det kan være
  bakgrunnsstyringen. Det er **uavklart** og står i den manuelle sjekken.
- Advarslene i terminalen er andre enn sist: `Gtk-WARNING: Use GtkSettings:gtk-interface-color-scheme instead`,
  som kommer fra Siril sin egen kode (`callbacks.c:270`, `gtk-application-prefer-dark-theme`), og
  `Gdk-WARNING: gdk_frame_timings_presented() called on skipped frame` ved oppstart. Ingen av dem
  kommer fra denne grenen. `GtkGizmo`-advarselen fra forrige trial kom ikke denne gangen.

## For senere

- `Gtk-WARNING` om `gtk-interface-color-scheme` i `callbacks.c`: en egen sak for Siril, ikke denne
  grenen.
- Musepekeren over skillet mellom bildet og sidepanelet (fra `learning.md`, egen sak).
- De 28 andre kallene til `gtk_window_set_transient_for` gjør fortsatt vinduene til barnevinduer
  (skive 5).
- Merknadene fra den ferske reviewen, som skal stå i PR-beskrivelsen: plasseringen av ikke-modale
  dialoger, at unntakene i ⌘-fangeren ikke sjekker modifikatorer, at fangeren ikke er testet med
  ekte eldre GTK, og at menyen kan blande språk.
