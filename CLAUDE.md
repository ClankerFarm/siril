# CLAUDE.md

Dette repoet er en kopi av det offisielle [Siril](https://gitlab.com/free-astro/siril)-prosjektet
og er lisensiert under GPL-3 (`LICENSE.md`). Standardgrenen er `master`, som upstream.

- Språk: C (gnu11) og C++ (C++17), med Meson og Ninja.
- Bygg: `meson setup _build` og `ninja -C _build`. Uten GUI: `meson setup _build -Dgtk=false`.
  Undermodulene `subprojects/librtprocess` og `subprojects/yyjson` må hentes først:
  `git submodule update --init subprojects/librtprocess subprojects/yyjson`.
- Tester: `meson setup _build -Dcriterion=true` (krever Criterion), så
  `meson test -C _build --no-suite perfs`.
- Formatter: ingen felles formatter. Følg `.editorconfig` og stilen i filen du endrer.
- Linter: `scripts/lint-gtk-includes.sh src`.
- Avhengigheter: se `build/build-image/Dockerfile.debian-latest` og `.github/workflows/ci.yml`.

Upstream-filer røres minst mulig, så endringer kan sendes tilbake til Siril. Legg heller til
nye filer, og hold ClankerFarm-filene (`CLAUDE.md`, `SECURITY.md`, `.github/`) adskilt fra
upstream-koden. Ny kode er GPL-3 som resten av prosjektet; ikke legg inn PolyForm-lisens.

Følg ClankerFarm-standarden. Pluginen `clanker-workflow` laster arbeidsvanene inn i starten av
hver økt:
https://github.com/ClankerFarm/clanker-farm-standard/blob/main/plugins/clanker-workflow/working-habits.md

Kort:
- Spør før push til `master`, merge, sletting, endring av innstillinger og publisering.
- Commit og push bare når du blir bedt om det; lag gren først hvis du står på `master`.
- Aldri hemmeligheter eller ekte persondata i repo, kommandoer eller svar. Testdata er oppdiktet.
- Les tilstanden tilbake etter en endring.
