# AGENTS.md

This repo is a copy of the official [Siril](https://gitlab.com/free-astro/siril) project, licensed
under GPL-3 (`LICENSE.md`). The default branch is `master`, as in upstream.

- Language: C (gnu11) and C++ (C++17), built with Meson, Ninja and CMake.
- Build: `meson setup _build`, then `ninja -C _build`. Without the GUI: `meson setup _build -Dgtk=false`.
  Fetch these submodules first, unless both libraries are installed on the system:
  `git submodule update --init subprojects/librtprocess subprojects/yyjson`.
- Dependencies: `.github/workflows/ci.yml` (Ubuntu, without the GUI),
  `.github/workflows/macos-build.yml` (macOS, with the compiler flags and Meson options it needs) and
  `build/build-image/Dockerfile.debian-latest` (Debian, with the GUI, without Criterion).
- Formatter: none. Follow `.editorconfig`, K&R style (`CONTRIBUTING.md`) and the file you change.
- Linter: `scripts/lint-gtk-includes.sh src`
- Tests: `meson setup _build -Dcriterion=true` (needs Criterion), then
  `meson test -C _build --no-suite perfs`.

Change upstream files as little as possible, so that changes can be sent back to Siril. Add new files
instead, and keep the ClankerFarm files (`AGENTS.md`, `CLAUDE.md`, `SECURITY.md`, `.github/`) apart
from the upstream code. New code is under GPL-3 like the rest of the project; do not add a PolyForm
license.

Follow the ClankerFarm standard. In Claude Code the `clanker-workflow` plugin loads the working habits
at the start of every session. In other tools, read them before you change anything:
https://github.com/ClankerFarm/clanker-farm-standard/blob/main/plugins/clanker-workflow/working-habits.md
