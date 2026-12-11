# AGENTS.md

**FirefoNX** is Firefox on the Nintendo Switch (LKL in an `.nro`, then a cross-built Firefox guest). Fork of [Firefox Ounce](https://github.com/shodowlo/firefox-ounce) for the original Switch. Install and builds: [README.md](README.md).

In most scenarios, changes should be as small as possible, but for more complex issues, larger changes are permitted as long as the code is efficient. Do not edit `third_party/` unless you have to — launcher assets go in `gx/launcher/borealis_resources/`. Do not commit images or build output (`profile.ext4`, `firefox.ext4`, `gx/dist-nx/`).

## Changes

When making changes to the codebase, always create a feature/bugfix, etc. branch and open a pull request once the changes are ready. Do NOT merge changes straight into main.

## Codebase

Almost everything lives under **`gx/`**:

- **`gx/launcher/`** — UI before Firefox (Borealis in `borealis_*.cpp`, shared C in `launcher_*.c`).
- **`gx/guest/`** — Guest-side graphics/process glue.
- **`gx/build-nx.sh`** (+ `gx/build-lkl.sh`, `gx/build-pc.sh`) — What produces the shipping `.nro`.
- **`firefox/`** — Prefs, autoconfig, Firefox build scripts.
- **`scripts/build-switch1.sh`** — Usual entry point for a Switch 1 build.

## Commits, PRs, and comments

Do not overthink these.

- **Commits:** One clear line (`Fix bookmark save on exit`). Extra detail only if the why is not obvious.
- **PR titles:** Try to keep it as simple as possible, one line descriptions are highly encouraged.
- **PR descriptions:** What changed, why, how to test. A short paragraph is fine, longer descriptions are generally discouraged.
- **Code comments:** Only for non-obvious behavior (kernel quirks, threading, hardware). Keep all comments as brief as possible and skip comments that repeat the code.

Licenses are mixed; see [docs/licenses/README.md](docs/licenses/README.md).
