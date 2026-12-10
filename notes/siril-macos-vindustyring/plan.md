# Siril: native vindustyring på macOS

**Branch:** `0001-macos-vindustyring` i `github.com/ClankerFarm/siril`, laget fra Siril `master`.

**Goal:** Alle Siril-vinduer på macOS oppfører seg som i andre Mac-apper: ekte
trafikklysknapper, en Window-meny med macOS sine egne valg, og at flyttingen og
størrelsen på vinduet kan styres med de vanlige snarveiene. Endringen sendes til
Siril-prosjektet som en merge request.

## What remains, in order

- Next action: /cw-review pr (review-runder på PR #3)
- /cw-review pr

## Out of scope

- Å flytte koden til en ny GTK-versjon (Siril `master` er allerede på GTK4)
- Tema og utseende, ytelse og andre macOS-forbedringer
- Endringer i hvordan Siril oppfører seg på Linux og Windows
- Saken om at vinduer flytter seg til en ekstern skjerm (#657 hos Siril)

## Done

- 2026-12-05 — Skive 1: testapp med GTK 4.24.2, resultatene står i `spike.md`. Anbefaling: gå videre, med seks endringer i planen.
- 2026-12-05 — Skive 2, unntatt K10: Siril bygger lokalt uten nye Homebrew-pakker (bygget slår av libxisf og trenger stier til libomp og Homebrew sine headere), T10 gir 28 av 28 OK, og utgangstilstanden står i `baseline.md`. Nytt funn: Fn+Ctrl+piltast og Fn+Ctrl+R virker ikke i Siril, men de virket i testappen. Det må forklares i skive 4, før K4 kan bli grønn.
- 2026-12-05 — Skive 2, K10: `macos-build` er grønn på d398bbdeb i utkast-PR #3 (28 OK, 0 feil, 5 min 12 s).
- 2026-12-05 — Skive 3: Minimize (⌘M), Zoom og Bring All to Front er satt inn i `NSApp.windowsMenu` (`siril_macos_complete_window_menu`). K3 og ⌘M er sjekket i hovedvinduet, Statistikk og Python-editoren. Det er ikke sjekket: plottvinduet, T6, T12 og hvor `Gdk-CRITICAL gdk_surface_thaw_updates` og `GLib-GIO-CRITICAL g_task_return_int` kommer fra. Begge kom i kjøringen med skive 3, men aldri i skive 2. Alt dette tas i `/cw-trial`. Funn: dialoger fra `siril_open_dialog` er barnevinduer av hovedvinduet (`dialogs.c:258`), så Fill traff hovedvinduet, og dialogen ble minimert sammen med det. Det er flyttet til skive 5 etter avtale med utvikleren.
- 2026-12-05 — Skive 4: Siril sin ⌘-fanger slipper nå valgene i Window-menyen (⌘M) og «Flytt fokus til neste vindu» (⌘<, ⌘`, og med Shift ⌘> og ⌘~) videre til AppKit (`is_window_menu_shortcut` i `OS_utils.c`). Det gjelder bare eldre GTK der fangeren treffer. Med GTK 4.24 treffer den aldri (`GtkMacosContentView`). Målt med ekte taster av utvikleren, med en nøkkellogger som ikke er committet: med GTK 4.24 og skive 3 kommer alle tastene fram til AppKit. Fn+Ctrl+← (kommer som Home, keyCode 115), Fn+Ctrl+R, Fn+Ctrl+F, Fn+Ctrl+C og ⌘< virket i hovedvinduet og Statistikk. Det motsier utgangstilstanden fra skive 2, der Fn+Ctrl+piltast, R og ⌘< ikke virket. Årsaken er ikke funnet, men skive 3 (Window-menyen) er den eneste endringen i mellomtiden. Målt med syntetiske taster og fangeren tvunget på, som med eldre GTK: ⌘M minimerer bare med endringen, ⇧⌘M og ⌘O går fortsatt til Siril. T10: 28 av 28 OK. Ikke sjekket: K4 og K6 i Python-editoren og plottvinduet, T5, T7, T8 og T9. Det tas i `/cw-trial`. Avvik fra planen: AppKit sine valg Fill, Center og Move & Resize er ikke `NSMenuItem`-er i `NSApp.windowsMenu`, så unntakslisten dekker dem ikke. De har ikke ⌘ og går uansett utenom fangeren. Diffen er 32 linjer mot anslaget 15–30.
- 2026-12-05 — Skive 5: en felles krok i en ny fil, `src/gui-gtk4/macos_windows.c`, lytter på `gtk_window_get_toplevels()`, som tar med alle vinduer, også de som ikke er koblet til appen. Kroken slår på ekte trafikklys for alle headerbarer, slår av fullskjerm for vinduer som ikke kan endre størrelse, og gjør at modale vinduer ikke kan minimeres. `siril_open_dialog` setter bare `transient_for` på modale dialoger på macOS, så de andre dialogene ikke lenger er barnevinduer av hovedvinduet (bestemt med utvikleren). Sjekket av utvikleren: T6, K2, T3, T4 og T7. Sjekket av Claude i Siril-dev: K1 i Statistikk, og Fill og Minimize treffer bare Statistikk. T10: 28 av 28 OK. Avvik fra planen: de fem eksisterende kallene til `use_native_controls` står igjen, så færre upstream-filer endres. T7 feilet først, fordi ⌘M minimerte avslutt-dialogen, og ble rettet i kroken. Lisenshodet, `#include` og meson-linja ligger ikke bak `#ifdef OS_OSX`, og det godtas som unntak i K11. Diffen er rundt 135 linjer mot anslaget 30–60, mest i den nye filen. De 28 andre kallene til `gtk_window_set_transient_for` er ikke endret, så de vinduene er fortsatt barnevinduer. Funn til `/cw-trial`: Window-menyen viser ikke hovedvinduet i lista over åpne vinduer (K3, skive 3). Utvikleren så ingen liste i hovedvinduet, og Claude så bare «Statistics». Årsaken er ikke funnet.

- 2026-12-05 — Trial på `569553cd9`: testløpet 28 av 28 OK, K11 OK med avtalte unntak, Window-menyen har alle valg. Funn: Window-menyen viser ingen liste over åpne vinduer (K3). Tastetilfellene T3–T5, T8, T9, T11, T12, K7 og K8 er igjen for utvikleren. Se `trial.md`.

- 2026-12-06 — Manuell sjekk av trial: utvikleren meldte at alt fungerte.

- 2026-12-06 — Bug-skive K3: hovedvinduet (`control_window`) hadde ingen GTK-tittel, og AppKit tar ikke med vinduer med tom tittel i lista i Window-menyen. Klasse: plattform og kjøretid. Bekreftet med `lldb` i kjørende Siril: `title` var tom og `excludedFromWindowsMenu` 0. Med `setTitle:` dukket vinduet opp med en gang. Rettet i `main.c` med `gtk_window_set_title(control_window, "Siril")` i den eksisterende `OS_OSX`-blokken. Headerbaren viser sin egen tittel, så ingenting endrer seg i vinduet. Sjekket av Claude: Window-menyen viser «Siril», med Preferences åpen viser den «Preferences» og «Siril», og når «Siril» velges, blir hovedvinduet hovedvindu. T10: 28 av 28 OK. Søk etter samme klasse: alle andre vinduer i `uifiles/` og i koden har tittel, unntatt `siril_intro.c` (omvisningen) og meldingsdialoger med tom tittel, som er modale. Funnet i slice 5 der bare «Statistics» ble vist, stemmer med dette. Diffen er 4 linjer.

- 2026-12-06 — Trial på `a419cab07`: testløpet 28 av 28 OK lokalt og i CI, K11 OK, K3 er nå oppfylt (lista viser «Siril» og dialogene). Uavklart: grå Fill og Full Screen i bakgrunnen, og ett bytte til «Siril» fra lista som ikke tok. Se `trial.md`.

- 2026-12-06 — Manuell sjekk av trial på `a419cab07`: begge uavklarte punktene virker med Siril foran, og ⌘< går rundt tre vinduer. Alt OK.

## Decided

- 2026-12-06 — K3 snevres ikke inn. Lista over åpne vinduer i Window-menyen rettes i en bug-skive før PR #3 gjøres klar (utvikleren, etter `/cw-review`).

- 2026-12-05 — Skive 5: dialoger fra `siril_open_dialog` er ikke lenger barnevinduer på macOS, med unntak av modale. Kroken ligger i en ny fil, og de fem kallene til `use_native_controls` blir stående.
- 2026-12-04 — Planen er godkjent av utvikleren, etter plansjekken og beslutningen om ⌘W.
- 2026-12-04 — Spor: **Normal**. Endringen påvirker hvordan GUI-et oppfører seg. Den rører ikke sikkerhet, data, andre systemer eller nettet, og den innfører ingen ny arkitektur.
- 2026-12-04 — ~~Koden lever i en egen fork på GitLab.~~ Erstattet samme dag av linjen under, fordi utvikleren ikke har GitLab-konto.
- 2026-12-04 — Koden lever i et offentlig repo i organisasjonen ClankerFarm, `ClankerFarm/siril`. Det har Siril sin historikk fra `master` og remoten `upstream` til `gitlab.com/free-astro/siril`. Det er offentlig fordi Siril er GPL-lisensiert og macOS-bygg i GitHub Actions bare er gratis for offentlige repoer. En lokal klone i `~/Programmering/siril` brukes til å bygge og teste.
- 2026-12-04 — Bidraget sendes til Siril på GitLab, som merge request eller som patch lagt ved en sak. GitLab-kontoen lages først når endringen er klar. Fram til da går PR-er og review på GitHub, mot `master` i `ClankerFarm/siril`.
- 2026-12-04 — Endringen sendes tilbake til Siril som en merge request, med `master` som utgangspunkt.
- 2026-12-04 — Funksjoner: (a) macOS sine ekte trafikklysknapper og menyen på den grønne knappen, (b) en Window-meny med Minimer (⌘M), Zoom, Fyll, Sentrer, Flytt og endre størrelse (Fn+Ctrl-snarveiene) og Hent alle frem, (c) macOS sin snarvei for å bytte mellom vinduer (⌘< på norsk tastatur, ⌘` på amerikansk), (d) fullskjerm med Fn+F.
- 2026-12-04 — Gjelder hovedvinduet, dialogvinduer og egne vinduer. Popup-menyer og verktøytips tas ikke med.
- 2026-12-04 — En liten testapp bygges før Siril endres. Den ligger i en mappe for engangsfiler og sendes ikke videre.
- 2026-12-04 — Linux og Windows skal ikke endre seg. All ny kode ligger bak `#ifdef OS_OSX` (Siril sin vanlige måte, i stedet for `GDK_WINDOWING_QUARTZ` fra GTK3).
- 2026-12-04 — Ferdig når utvikleren har gått gjennom sjekklisten for (a)–(d), og en GitHub Actions-jobb som bygger Siril på macOS, er grønn. Linux og Windows sjekkes av `#ifdef OS_OSX`-kravet, og av Siril sin egen testing når bidraget sendes.
- 2026-12-04 — Byggeverktøy og avhengigheter installeres lokalt med Homebrew. Siril bygges lokalt, fordi hver runde blir mye raskere enn i skyen, og testingen uansett må skje på Macen.
- 2026-12-04 — Bygger på GTK4 i `master`. Versjon 1.4.5 bruker GTK3, men den koden er fjernet i `master`. Testappen bruker derfor også GTK4.
- 2026-12-04 — ~~⌘-fangeren får en liste over unntak for ⌘M, ⌘` og ⌃⌘F.~~ Erstattet 2026-12-05, se under.
- 2026-12-04 — ⌘W beholder Siril sin betydning «lukk bildet» i hovedvinduet og står ikke på listen over unntak. I dialoger lukker ⌘W vinduet hvis skive 1 viser at GTK gjør det.
- 2026-12-04 — Trafikklysene og Window-menyen settes opp ett felles sted og gjelder alle vinduer, i stedet for at de 66 vinduene endres ett og ett.
- 2026-12-04 — Ingen enhetstester for macOS-koden. Den sjekkes for hånd på Macen, og bygget sjekkes av macOS-jobben i GitHub Actions.
- 2026-12-05 — Utvikleren godkjente de seks endringene fra `spike.md`: K7 og T9 bruker Fn+F i stedet for ⌃⌘F. K6 og T5 bruker macOS sin snarvei for å bytte vindu (⌘< på norsk tastatur). Skive 3 setter Minimize, Zoom og Bring All to Front inn i `NSApp.windowsMenu` i stedet for å lage en menylinje. Skive 4 måler først om fangeren trengs med GTK 4.24, og unntakene slipper gjennom tastene i Window-menyen pluss ⌘< og ⌘`. Skive 5 bruker en annen krok enn `window-added` og slår av fullskjerm for faste vinduer. T6 sjekker også fullskjerm på faste vinduer.

## Fakta fra koden (master 53828ab, 2026-11-27)

- Ekte trafikklys slås allerede på i fem filer med `gtk_header_bar_set_use_native_controls`: `main.c:575` (hovedvinduet), `sequence_list.c:85`, `about_dialog.c:91`, `file_browser.c:3017` og `pixelmath.c:1286`. Alle ligger bak `#if defined(OS_OSX) && GTK_CHECK_VERSION(4, 18, 0)`.
- Siril krever GTK 4.12 (`meson.build:269`), mens funksjonen over krever 4.18. Ny kode må derfor ligge bak den samme `GTK_CHECK_VERSION(4, 18, 0)`.
- Vinduer: 66 i `uifiles/` (61 `GtkWindow` og 5 `GtkApplicationWindow`) og `GtkShortcutsWindow` i `siril-shortcuts.ui`. I tillegg lages 13 vinduer i koden med `gtk_window_new()`, for eksempel `message_dialog.c:225` og `siril_plot.c:724`. 5 vinduer har en headerbar: 3 fra `.ui` og 2 laget i koden.
- `siril_open_dialog(id)` (`dialogs.c:224`) kalles 74 ganger. Vinduene fra `gtk_window_new()` og Python-editoren (`python_gui.c:2716`) går ikke gjennom den.
- Bare `control_window` er koblet til `GtkApplication` (`main.c:567`). Signalet `window-added` fanger derfor sannsynligvis ikke opp dialogene. Skive 1 sjekker det.
- Siril setter aldri opp en menylinje med `gtk_application_set_menubar` og har ingen Window-meny. GTK legger selv til Innstillinger og Om i Application-menyen (`main.c:578-582`).
- `siril_macos_fix_keyboard_shortcuts()` (`OS_utils.c:1278-1298`) sender alle ⌘-taster i GDK-vinduer til GTK og slipper dem ikke videre (`return nil`). Fn+Ctrl-snarveiene har ikke ⌘ og går derfor fri allerede.
- Siril har allerede disse snarveiene: ⌘W lukker bildet eller sekvensen (`callbacks.c:2059`), ⌘F er Siril sin egen fullskjerm som også skjuler paneler (`callbacks.c:2061`), og ⌘O åpner (`callbacks.c:2053`). I Python-editoren er «gjør om» ⌘Y (`python_gui.c:264`).
- Den røde knappen i hovedvinduet avslutter Siril (`siril_quit`, `callbacks.c:3297`). Den spør om ulagrede skript, og om du er sikker hvis `silent_quit` er av. Ulagrede bilder sjekkes ikke.
- GTK4-utgaven av Siril lagrer ikke vindusposisjon, bare størrelse og om vinduet er maksimert (`callbacks.c:3193-3247`).
- Siril sitt eget testløp krever `-Dcriterion=true` (`meson_options.txt:99`). Uten det kjøres null tester.
- Siril sin automatiske testing er satt opp for GitLab (`.gitlab-ci.yml`) og kjører ikke på GitHub. macOS-jobben der kjører bare i Siril sitt eget prosjekt (`.gitlab-ci.yml:207`), og Linux- og Windows-jobbene kompilerer ikke kode bak `OS_OSX`.

## Akseptansekriterier

Hvert punkt sjekkes av utvikleren for hånd på Macen, med navn på punktet, i hovedvinduet og i
dialogen Statistikk (`StatWindow`), med mindre noe annet står. Det krever macOS 15 eller nyere,
fordi Fn+Ctrl-snarveiene kom da.

- **K1:** Vinduet har macOS sine egne trafikklysknapper øverst til venstre, og det finnes ingen GTK-tegnede knapper til høyre.
- **K2:** Når du holder over den grønne knappen, vises macOS sin meny med Fyll, Sentrer, Flytt og endre størrelse og Fullskjerm.
- **K3:** Menylinjen har en Window-meny med Minimer, Zoom, Fyll, Sentrer, Flytt og endre størrelse og Hent alle frem, og under dem en liste over åpne Siril-vinduer.
- **K4:** Fn+Ctrl+F fyller skjermen, Fn+Ctrl+C sentrerer vinduet og Fn+Ctrl+piltast legger vinduet til en halvdel. Fn+Ctrl+R setter vinduet tilbake.
- **K5:** ⌘M minimerer vinduet.
- **K6:** macOS sin snarvei for «Flytt fokus til neste vindu» (⌘< på norsk tastatur) bytter mellom åpne Siril-vinduer.
- **K7:** Fn+F slår macOS sin fullskjerm av og på.
- **K8:** ⌘W lukker bildet i hovedvinduet, som før. I Statistikk-dialogen lukker ⌘W dialogen, hvis skive 1 viser at GTK gjør det. Ellers skjer ingenting der.
- **K9:** ⌘O og ⌘F i hovedvinduet, og ⌘Z og ⌘Y i Python-editoren, virker som før.
- **K10:** GitHub Actions-jobben `macos-build` i `ClankerFarm/siril` er grønn på siste commit. Den bygger Siril med `-Dcriterion=true` og kjører `meson test --no-suite perfs`.
- **K11:** Hver linje som er lagt til eller endret i `src/`, ligger bak `#ifdef OS_OSX` eller `#if defined(OS_OSX)`. Det sjekkes med et skript over `git diff master` i `/cw-trial`.

## Testtilfeller

Det trengs ingen bildedata for å teste vindusstyring. Der et bilde må være åpent, brukes et
syntetisk testbilde fra Siril sine egne tester eller et tomt bilde laget i Siril.

**Vanlige tilfeller**
- **T1:** Hovedvinduet sjekkes mot K1–K8. Forventet: alle punktene virker.
- **T2:** Statistikk-dialogen (`StatWindow`, som ikke har egen headerbar) sjekkes mot K1–K8. Forventet: alle punktene virker.
- **T3:** Python-editoren, som ikke åpnes via `siril_open_dialog`, sjekkes mot K1, K3 og K4. Forventet: alle punktene virker.
- **T4:** Et plottvindu (`siril_plot.c`, laget med `gtk_window_new()`) sjekkes mot K1, K3 og K4. Forventet: alle punktene virker.
- **T5:** Med tre Siril-vinduer åpne trykker du ⌘< gjentatte ganger. Forventet: fokus går rundt alle tre, og bare Siril-vinduer er med.

**Tilfeller som skal feile eller ikke gjøre noe**
- **T6:** Fn+Ctrl+F, Fn+F og den grønne knappen på en dialog som ikke kan endre størrelse. Forventet: vinduet beholder størrelsen, Fyll og Fullskjerm er grå i Window-menyen, vinduet går ikke i fullskjerm, og ingen advarsel fra GTK vises i terminalen.
- **T7:** ⌘M mens meldingsdialogen «Are you sure you want to quit?» er åpen. Forventet: meldingsdialogen minimeres ikke og blir liggende foran hovedvinduet, og Siril krasjer ikke.
- **T8:** Fn+Ctrl+F mens en popup-meny er åpen. Forventet: ingen vinduer forsvinner, og popup-menyer lukkes fortsatt når du klikker utenfor. Det siste er den gamle feilen som `siril_macos_fix_popover_autohide` ble laget for.
- **T9:** ⌘F og så Fn+F i hovedvinduet, og så omvendt. Forventet: som bestemt i åpent spørsmål 1. Panelene står på slutten likt som før første tast.

**Sikkerhet:** gjelder ikke. Endringen leser ingen inndata, bruker ingen hemmeligheter, går ikke på nettet og ber ikke om nye tillatelser.

**Resultatet lest tilbake**
- **T10:** Siril sitt eget testløp gir en oppsummering. Med `meson setup -Dcriterion=true` og `meson test --no-suite perfs` skal antallet tester være over 0, og alle skal være grønne.

**Regresjon**
- **T11:** K9 i hovedvinduet og Python-editoren.
- **T12:** Python-editoren har fortsatt sin egen menylinje inne i vinduet.
- **T13:** T10 kjøres på nytt etter siste skive.
- **T14:** K10 etter siste push.
- **T15:** K11 over hele diffen mot `master`.

## Skiver

### Skive 1: test med en liten GTK4-app
- **HITL.** Dette er første skive av noe nytt, og utvikleren må trykke på tastene.
- **Blocked by:** ingen.
- **Filer:** en GTK4-app på rundt 100 linjer i scratchpad, ikke i noen repo. Den lager vinduer slik Siril gjør: ett hovedvindu koblet til appen, ett vindu fra GtkBuilder uten `set_application` og ett fra `gtk_window_new()`. Resultatene skrives i `notes/siril-macos-vindustyring/spike.md`.
- **Svarer på:**
  1. Gir `gtk_header_bar_set_use_native_controls` menyen på den grønne knappen (K2)?
  2. Får et vindu uten egen headerbar macOS-knapper eller GTK-knapper? Må det få en headerbar for at de ekte knappene skal kunne slås på?
  3. Gir en `Window`-meny i `gtk_application_set_menubar` macOS sine egne valg, eller må `NSApp.windowsMenu` settes med Objective-C? Viser lista over åpne vinduer også vinduer som ikke er koblet til appen?
  4. Virker Fn+Ctrl+F og ⌘M i testappen?
  5. Blokkerer en kopi av Siril sin ⌘-fanger ⌘M, ⌘` og ⌃⌘F, og virker listen over unntak for alle tre?
  6. Utløses `window-added` for vinduene som ikke er koblet til appen? Hvis ikke: hvilken krok fanger opp alle tre vinduene?
- **Testtilfeller:** K1–K7 på de tre vinduene i testappen, samt T6.
- **Diff:** 0 linjer i Siril.

### Skive 2: lokalt bygg av Siril og måling av utgangstilstanden
- **HITL.** Den installerer Homebrew-pakker på Macen.
- **Blocked by:** ingen.
- **Filer:** `.github/workflows/macos-build.yml`, som tas ut av bidraget til Siril, og `notes/siril-macos-vindustyring/baseline.md`. Baseline-filen inneholder byggstegene og resultatene: K1–K9 før endringen, GTK-versjonen fra Homebrew (må være 4.18 eller nyere) og om Siril har en Window-meny i dag. Den lokale byggeoppskriften og Actions-jobben bruker de samme Homebrew-pakkene.
- **Testtilfeller:** T1–T4, T10, T11 og T12 før endringen, og K10 på `master`.
- **Diff:** rundt 40–70 linjer YAML, ingen i `src/`.

### Skive 3: Window-meny i Siril
- **HITL.** Det er den første endringen i Siril, og den må sjekkes for hånd.
- **Blocked by:** 1 og 2.
- **Filer:** `src/core/OS_utils.c` og `.h` (Objective-C) og et kall fra `src/main.c`. Ingen `gtk_application_set_menubar`: Minimize (⌘M), Zoom og Bring All to Front settes inn i `NSApp.windowsMenu`, som GTK allerede lager og macOS fyller med resten (skive 1).
- **Testtilfeller:** K3 og K4 i T1–T4, samt T6 og T12.
- **Diff:** rundt 20–40 linjer.

### Skive 4: ⌘-snarveiene slipper gjennom
- **AFK.** Tastene sjekkes til slutt av utvikleren i `/cw-trial`.
- **Blocked by:** 3. ⌘M trenger et menyvalg å treffe.
- **Filer:** `src/core/OS_utils.c`. Med GTK 4.24 treffer fangeren ikke (`GtkMacosContentView`), og GTK får ⌘-tastene selv (skive 1). Skive 2 måler om ⌘O, ⌘W og ⌘F virker i Siril uten fangeren. Fangeren får unntak som slipper gjennom alt som har en `keyEquivalent` i `NSApp.windowsMenu`, pluss ⌘< og ⌘`, så det virker også med eldre GTK der fangeren treffer.
- **Testtilfeller:** K5–K9, T5, T7, T8, T9 og T11.
- **Diff:** rundt 15–30 linjer.

### Skive 5: ekte trafikklys i alle vinduer
- **HITL.** Det er en visuell endring som gjelder mange vinduer.
- **Blocked by:** 3. Begge skivene endrer `src/main.c`, så de kjøres etter hverandre.
- **Filer:** `src/gui-gtk4/dialogs.c` (`siril_open_dialog`) og stedene med `gtk_window_new()`, eller én global krok i Objective-C (`NSWindowDidBecomeKeyNotification`) i `src/core/OS_utils.c`. `window-added` holder ikke (skive 1). Vinduer uten headerbar får ekte knapper uten endring. Kroken slår av fullskjerm (`NSWindowCollectionBehaviorFullScreenNone`) for vinduer som ikke kan endre størrelse. De fire andre stedene som slår på trafikklysene i dag, flyttes inn i den felles kroken.
- **Barnevinduer (fra skive 3):** `siril_open_dialog` setter `transient_for` til hovedvinduet (`dialogs.c:258`). På macOS blir dialogen da et barnevindu: Fill og Fn+Ctrl går til hovedvinduet, og dialogen blir minimert sammen med det. Skiva bestemmer, sammen med utvikleren, om dialogene skal løses fra hovedvinduet på macOS, og finner ut hvordan i GTK 4.24, før noe endres.
- **Testtilfeller:** K1 og K2 i T1–T4, samt T6. K4 i Statistikk (T2).
- **Diff:** rundt 30–60 linjer, mer hvis barnevinduene løses.

`/cw-trial` kjører alle T-tilfellene, også T13, T14 og T15.

## Grenser for kjøringen

- Høyst tre forsøk på å rette den samme feilen. Deretter stopper vi og spør.
- Ingen tidsgrense per skive.
- `/cw-trial` kjører hvert testtilfelle én gang.

## Åpne spørsmål

1. **⌘F og Fn+F.** Siril sin ⌘F skjuler paneler, mens macOS sin Fn+F og den grønne knappen gir vanlig fullskjerm. Anbefaling: begge beholdes som de er, og T9 sjekker at de ikke ødelegger for hverandre.
2. ~~**Felles krok.**~~ Avgjort 2026-12-05: `window-added` holder ikke. Se skive 5.
3. **Språk.** Anbefaling: engelsk i commit-meldinger og kode, siden bidraget skal til Siril, og norsk i `notes/` og i PR-ene på GitHub. Mappene `notes/` og `.github/` tas ut av bidraget før det sendes.

## Plan check

Uavhengig agent, 2026-12-04, mot master 53828ab: 2 blokkere, 12 bør fikses og 16 merknader.

- Fikset: T5 og T10 er fjernet. GTK4-Siril lagrer ikke vindusposisjon (`callbacks.c:3193-3247`), og konfigurasjonsfilen heter `config.<major>.<minor>.ini`.
- Bestemt av utvikleren 2026-12-04: ⌘W beholder «lukk bildet» og står ikke på listen over unntak.
- Fikset: faktafeil. Det er fire andre filer, ikke fem, og 74 kall, ikke 76. Linjenumrene er rettet.
- Endret etter planen ble godkjent: repoet ligger på GitHub i stedet for GitLab. K10 er en macOS-jobb i Actions, og K11 og T15 sjekker `#ifdef`. Skive 0 er fjernet, og Actions-jobben er lagt til skive 2.
- Fikset: lagt til kravet om `GTK_CHECK_VERSION(4, 18, 0)`, de 13 vinduene laget med `gtk_window_new()` (nytt T4), `-Dcriterion=true` for testløpet, jobbene listet ved navn, skive 0 for forken, rekkefølgen mellom skive 3 og 5, og ⌘F mot ⌃⌘F (T9 og åpent spørsmål 1).
- Fikset: T7 og T9 har nå forventninger som kan sjekkes. T13 og T14 kjøres i `/cw-trial`. Kravet om macOS 15 er lagt til.
- Fikset: de uverifiserte antagelsene A1–A8 er lagt inn som spørsmål i skive 1 eller som målinger i skive 2.

## Review

### Fersk review, 2026-12-06, `origin/master...5ca415e76`

Ingen blokkere i koden. Trialen gjelder for HEAD.

- **Bør fikses, K3:** lista over åpne vinduer mangler. Den rettes i en bug-skive, se Decided.
- **Bør fikses, dialoger:** ikke-modale dialoger fra `siril_open_dialog` har ikke lenger `transient_for` på macOS (`dialogs.c:257-262`). Derfor plasserer AppKit dem, og GTK sentrerer dem ikke over hovedvinduet. Det følger av beslutningen i skive 5, og utvikleren så ikke noe galt i den manuelle sjekken. Det skal stå i PR-beskrivelsen. De 28 andre kallene til `transient_for` står under *For senere* i `trial.md`.
- **Merknad, `is_window_menu_shortcut`:** tegnene `<`, `>`, `` ` `` og `~` slippes gjennom uten at modifikatorene sjekkes, så for eksempel ⌥⌘< og ⇧⌘, på amerikansk tastatur går også til AppKit. Det rettes ikke: Siril har ingen slike snarveier i dag, fangeren treffer aldri med GTK 4.24, og en endring ville kreve trial på nytt. Det tas med hvis bug-skiva rører `OS_utils.c` uansett. Ellers står det i PR-beskrivelsen.
- **Merknad:** fangeren er bare testet med syntetiske taster med eldre GTK-oppførsel tvunget på, aldri med en ekte GTK eldre enn 4.24. Det skal stå i PR-beskrivelsen.
- **Merknad:** menyvalgene bruker `_()` og gir nye strenger å oversette, mens AppKit sine valg følger språket i systemet. Menyen kan derfor blande språk. Det skal stå i PR-beskrivelsen.

### Fersk review nr. 2, 2026-12-10, `origin/master...c1d9be080`

Ingen blokkere og ingen «bør fikses». Trialen på `a419cab07` gjelder for HEAD. Tre merknader:

- **K11, `src/tests/meson.build`:** bare linjene 7–11, som velger verdien, ligger i `if platform_osx`. De 8 linjene med `link_args` som bruker `test_ignore_unresolved_arg` ligger utenfor. Det avtalte unntaket gjelder hele filen: på Linux og Windows er verdien den gamle, og `ci` er grønn.
- **Tittelen på hovedvinduet (`main.c:592-595`):** hvis Siril ikke får satt en arbeidsmappe ved oppstart, setter `set_GUI_CWD` ingen tittelwidget, og headerbaren viser da «Siril» i stedet for ingenting. Kommentaren «not shown in the window itself» stemmer ikke helt i det tilfellet. Det rettes ikke: det er sjeldent, uskadelig og nok en forbedring, og en endring ville kreve trial på nytt. Det skal stå i PR-beskrivelsen.
- **`siril_macos_setup_all_windows` (`macos_windows.c:130`)** har ingen vakt mot å bli kalt to ganger. Den kalles én gang, og `setup_window` hopper over vinduer den har sett før, så et nytt kall ville bare gi doble, uskadelige tilbakekall. Det rettes ikke.

