# AGENTS.md

Notes for anyone (human or agent) hacking on **FirefoNX** — Firefox on the Nintendo Switch. We boot a small Linux kernel (LKL) inside a homebrew `.nro`, then run a cross-built Firefox as the guest. Upstream DNA is [Firefox Ounce](https://github.com/shodowlo/firefox-ounce); this fork targets the original Switch.

Start with [README.md](README.md) for install and the full build story.

## Ground rules

Keep diffs small and match the file you are in. Leave `third_party/` alone unless the task really needs it — launcher-specific UI assets live in `gx/launcher/borealis_resources/`. Do not commit `profile.ext4`, `firefox.ext4`, or stuff under `gx/dist-nx/`.

## How the repo is laid out

Most day-to-day work is under **`gx/`**. That is the Switch stack: build scripts, the launcher you see before Firefox opens, and guest glue (graphics, process, and so on).

- **`gx/launcher/`** — Home screen, settings, updates, bookmarks. Borealis UI is in `borealis_*.cpp`; shared logic is in `launcher_*.c` / `launcher_api.h`. `main.c` is the older framebuffer launcher if Borealis is off.
- **`gx/guest/`** — What runs inside the Linux guest next to Firefox.
- **`gx/build-lkl.sh`**, **`gx/build-pc.sh`**, **`gx/build-nx.sh`** — Kernel, PC sysroot (`PC_OUT`, e.g. `libgxproc.so`), then the `.nro` you ship.
- **`firefox/`** — Default prefs, autoconfig, Firefox build helpers, and simple `www/` pages for manual testing.
- **`scripts/`** — Convenience entry points; **`build-switch1.sh`** is the usual Switch 1 build (devkitPro checks, then `gx/build-nx.sh`).
- **`nro/`** — A small standalone LKL boot sample. The real release path goes through `gx/`, but `nro/source/main.c` is a good read for kernel/thread/display quirks.

Rough runtime path: launcher picks what to open → writes launch args → same binary comes back as the browser → LKL starts → Firefox runs in the guest.

## Build (quick check)

From the repo root, with devkitPro **switch-dev** and `PC_OUT` set up:

```bash
bash gx/build-lkl.sh && NO_TESTS=1 bash gx/build-pc.sh && bash scripts/build-switch1.sh
```

You want **`gx/dist-nx/switch/firefox-nx/firefox-nx.nro`**. This fork is Switch 1 — leave `SWITCH2=1` alone unless you are deliberately working on Switch 2 / Ounce tooling.

## Where to look

| You want to… | Look in… |
|--------------|----------|
| Change the launcher or SD-card behavior | `gx/launcher/` |
| Tweak the Switch binary or packaging | `gx/build-nx.sh`, `scripts/build-switch1.sh` |
| Fix guest video/process/audio paths | `gx/guest/` |
| Change Firefox defaults or policy | `firefox/image/`, `firefox/autoconfig/` |
| Touch release CI | `.github/workflows/`, `scripts/ci-*.sh` |

## Commits, PRs, and comments

Write like a teammate, not a template engine.

**Commits:** Short imperative subject (`Fix bookmark save on exit`). Add a body line only when the why is not obvious.

**PRs:** Say what changed, why, and how to test. A few sentences is enough.

**Comments in code:** Only where something is not obvious — timing, kernel constraints, weird hardware behavior. The comments in `nro/source/main.c` are the right bar. Do not narrate every line you touch.

Same tone for review replies: direct and useful.

## Licenses

This tree mixes licenses (GPL-2.0, MPL-2.0, and others). See [docs/licenses/README.md](docs/licenses/README.md) and keep upstream headers when you copy or patch.