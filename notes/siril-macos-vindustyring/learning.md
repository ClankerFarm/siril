# Læring

- 2026-12-04 — Planen ble skrevet ut fra Siril 1.4.5 (GTK3), som var installert, før jeg leste `master` (GTK4). Fire beslutninger måtte tas på nytt. **Neste gang:** les hovedgrenen til mål-repoet før første grill-runde.
- 2026-12-04 — Plansjekken fant 2 blokkere: GTK4-Siril lagrer ikke vindusposisjon, og ⌘W betyr allerede «lukk bildet». Begge var antagelser jeg ikke hadde lest koden for. **Neste gang:** hver tast og hver «husker/lagrer»-påstand sjekkes med grep før planen vises.
- 2026-12-04 — Planen antok at utvikleren hadde GitLab-konto. Det fantes ikke, så repoet ble flyttet til GitHub etter godkjenning. **Neste gang:** spør i grillingen hvilke kontoer og plattformer utvikleren har, før planen bygger på dem.
- 2026-12-04 — På GitHub kan vi bygge macOS-koden i CI, noe en GitLab-fork av Siril ikke kan. Plattformbyttet ga en bedre sjekk enn den opprinnelige planen.
- 2026-12-04 — Repoet ble først laget på utviklerens private GitHub-bruker, etter min anbefaling. Utvikleren ville ha det i ClankerFarm, så det ble flyttet samme dag. **Neste gang:** nye repoer lages i ClankerFarm med mindre utvikleren sier noe annet, og i en anbefaling om hvor noe skal ligge, står organisasjonen først.
- 2026-12-05 — Planbranchen het `macos-native-window-management` og fulgte ikke den nye regelen `NNNN-navn` (#8 i standarden). Den fikk nytt navn, `0001-macos-vindustyring`, før skive 1. **Neste gang:** lag branchen med `scripts/neste-gren.sh`.
