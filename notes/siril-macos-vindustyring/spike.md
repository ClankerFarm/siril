# Skive 1: test med en liten GTK4-app

**Dato:** 2026-12-05. **Maskin:** macOS 27.2.1, norsk ISO-tastatur. **GTK:** 4.24.2 fra Homebrew.

Testappen (rundt 200 linjer Objective-C og C) lå i en scratchpad-mappe og er ikke lagt i repoet. Den
åpnet fire vinduer slik Siril lager dem:

- **A:** `GtkApplicationWindow` koblet til appen, med headerbar og `use_native_controls`
- **B:** `GtkWindow` fra GtkBuilder, uten `set_application` og uten headerbar
- **C:** `gtk_window_new()` med headerbar og `use_native_controls`
- **D:** `gtk_window_new()` med `resizable = FALSE` (for T6)

Valg ved oppstart: Window-meny fra `gtk_application_set_menubar`, egen meny med Objective-C, ingen
meny, eller våre valg flettet inn i `NSApp.windowsMenu` (`merge`). ⌘-fanger: ingen, en nøyaktig
kopi av Sirils, eller Sirils fanger som også kjenner igjen GTK 4.24 sin visning, med eller uten unntak.
Appen logget hver tast fra en lokal `NSEvent`-monitor og fra en `GtkEventControllerKey` på hvert
vindu, og skrev en rapport om hvert `NSWindow` og hele menylinjen.

Utvikleren sjekket alt i tabellen for hånd. Loggen ble lest underveis.

## Svar på spørsmålene i skive 1

1. **Grønn-knapp-menyen (K2):** Ja. Hold over den grønne knappen i A, B og C, og macOS sin meny med
   Fill, Center, Move & Resize og Full Screen kommer.
2. **Vindu uten headerbar:** B fikk macOS sine egne trafikklys, og ingen GTK-knapper. `styleMask`
   er `0xf` for B mot `0x800f` for A og C. A og C har i tillegg `fullSizeContentView`. **Et vindu
   trenger ikke headerbar for å få ekte knapper.** `use_native_controls` gjelder bare vinduer som
   allerede har en headerbar, for at GTK ikke skal tegne egne knapper i den.
3. **Window-meny:**
   - Når appen ikke setter noen menylinje, slik Siril i dag, lager GTK `NSApp.windowsMenu`.
     macOS fyller den med Fill (Fn+Ctrl+F), Center (Fn+Ctrl+C), Enter Full Screen (Fn+F),
     Move & Resize, Full Screen Tile og en liste over **alle** vinduene, også B, C og D, som ikke er
     koblet til appen. Den mangler Minimize og Zoom.
   - Med `gtk_application_set_menubar` og en undermeny som heter «Window» får vi bare våre egne
     valg. macOS legger ikke til noe.
   - En ny `NSMenu` satt med `[NSApp setWindowsMenu:]` gir **to** Window-menyer, vår og GTK sin.
   - **Det som virker:** sett inn Minimize (⌘M), Zoom og Bring All to Front i den
     `NSApp.windowsMenu` GTK allerede har laget. Da blir det én meny, og macOS legger selv til
     Minimize All, Zoom All og Arrange in Front som valg man ser med ⌥. Menyen finnes allerede når
     `activate` kjøres. **Objective-C er nødvendig, men bare rundt 10 linjer.**
4. **Fn+Ctrl+F og ⌘M:** Fn+Ctrl+F, C, R og piltastene virker i A, B og C uten endringer. ⌘M
   virker først når Minimize står i Window-menyen.
5. **Sirils ⌘-fanger:**
   - **Med GTK 4.24 gjør fangeren ingenting.** Innholdsvisningen heter `GtkMacosContentView`, så
     testen `hasPrefix:@"Gdk"` slår aldri til. GTK får likevel ⌘-tastene selv, med
     `GDK_META_MASK` (`mods=0x10000000` i loggen), og tasten går *også* videre til
     macOS-menyen. ⌘M minimerte og ⌘< byttet vindu med en nøyaktig kopi av Sirils fanger.
   - Når fangeren treffer, som med eldre GTK der visningen het `Gdk…`, stopper den ⌘M og ⌘<.
     Fn+F går fri, fordi den ikke har ⌘.
   - Med unntak for ⌘M og ⌘< virket begge igjen. ⌘W kom fortsatt fram til GTK
     (`[gtk] A fikk w mods=0x10000000`), slik Sirils «lukk bildet» trenger.
6. **`window-added`:** Utløses bare for A. B, C og D gir ingen signal. **Det trengs en annen
   krok** for trafikklys og stil. Valgene i Window-menyen og vinduslista trenger ingen krok, for
   macOS tar med alle vinduer av seg selv.

## Testtilfeller

| Tilfelle | A | B | C | D | Merknad |
|---|---|---|---|---|---|
| K1 ekte trafikklys, ingen GTK-knapper | ja | ja | ja | ja | |
| K2 meny på grønn knapp | ja | ja | ja | – | |
| K3 Window-meny med valg og vindusliste | ja | ja | ja | ja | med `merge` |
| K4 Fn+Ctrl+F/C/R/piler | ja | ja | ja | nei | D: se T6 |
| K5 ⌘M | ja | ja | – | – | når Minimize står i menyen |
| K6 bytt vindu | ja | | | | tasten er **⌘<** på norsk tastatur, ikke ⌘` |
| K7 fullskjerm | ja | | | | tasten er **Fn+F**, ikke ⌃⌘F |
| T6 Fn+Ctrl+F på D | | | | ja | ingenting skjer, Fill er grått, ingen GTK-advarsel |

Med ⌘M, ⌘< og ⌘W mener tabellen tastene uten Sirils fanger eller med listen over unntak.

**Funnet fra T6:** D kan likevel gå i fullskjerm, fra den grønne knappen eller med Fn+F.
Etterpå blir D liggende like stor som skjermen. `collectionBehavior` har `FullScreenPrimary` også
for vinduer som ikke kan endre størrelse. Det er en ekte feil for faste dialoger i Siril.

**⌘W (K8):** GTK lukker ikke et vindu på ⌘W av seg selv. Etter K8 skjer det da ingenting i
Statistikk-dialogen.

## Anbefaling: gå videre, med disse endringene i planen

Endringene trenger godkjenning fra utvikleren før de føres inn i planen.

1. **K7 og T9:** ⌃⌘F byttes med **Fn+F**, som er macOS sin snarvei og står i den innebygde
   menyen.
2. **K6 og T5:** ⌘` byttes med «macOS sin snarvei for *Flytt fokus til neste vindu*». Den er ⌘< på
   norsk tastatur. Unntakene i fangeren bør ikke gjenkjenne tegnet, siden tasten varierer med
   tastaturet. Et forslag er å slippe gjennom alt som har en `keyEquivalent` i `NSApp.windowsMenu`,
   og i tillegg ⌘< og ⌘`.
3. **Skive 3 blir mindre:** ingen `gtk_application_set_menubar`. Sett inn Minimize, Zoom og Bring All
   to Front i `NSApp.windowsMenu` med Objective-C i `OS_utils.c`, og kall det fra `main.c`.
4. **Skive 4 endrer innhold:** skive 2 må måle om Sirils ⌘-snarveier (⌘O, ⌘W, ⌘F) virker med
   GTK 4.24, når fangeren ikke treffer. Gjør de det, trenger fangeren bare en liste over unntak for
   eldre GTK, eller et sjekk på versjonen. Unntakene virker uansett, som kjøring 3b viser.
5. **Skive 5:** `window-added` holder ikke. Kroken må være `siril_open_dialog` pluss
   `gtk_window_new()`-stedene, slik åpent spørsmål 2 foreslår. Den kan også være en global
   `notify::realized` eller et `NSWindowDidBecomeKeyNotification` i Objective-C. Vinduer uten
   headerbar trenger ingenting for å få ekte knapper. Skive 5 bør i tillegg slå av fullskjerm
   (`NSWindowCollectionBehaviorFullScreenNone`) for vinduer som ikke kan endre størrelse.
6. Den nye kroken og fullskjermfeilen for faste vinduer bør legges inn i T6.

**Commit:** se commiten som la til denne filen.
