# AGENTS.md

Guide for coding agents working in **FirefoNX** — a Nintendo Switch homebrew port of Firefox (forked from [Firefox Ounce](https://github.com/shodowlo/firefox-ounce)). The app runs Linux (LKL) inside an `.nro`, then launches a cross-compiled Firefox guest.

## Before you edit

- Read [README.md](README.md) for install, features, and the canonical build command.
- Prefer **small, focused diffs**. Match existing style in the file you touch.
- **`third_party/`** is vendored upstream code (Borealis, etc.). Avoid changing it unless the task explicitly requires it; launcher-specific overrides live under `gx/launcher/borealis_resources/`.
- Runtime artifacts (`profile.ext4`, `firefox.ext4`) and large build outputs are external or under `gx/dist-nx/` — do not commit them.

## Repository map

```
FirefoNX/
├── gx/                 # Core “GX” stack: LKL integration, Switch build, launcher, guest stubs
├── nro/                # Standalone LKL boot NRO (lower-level; FirefoNX build path uses gx/)
├── firefox/            # Firefox profile prefs, autoconfig, test pages, Firefox build scripts
├── scripts/            # Thin wrappers around gx/ builds (Switch 1, NRO, busybox, CI helpers)
├── pc-test/            # PC-side test harness pieces
├── assets/             # Repo assets
├── docs/licenses/      # Third-party license texts
└── third_party/        # Vendored dependencies (chiefly Borealis)
```

### `gx/` — where most Switch logic lives

| Path | Role |
|------|------|
| `gx/build-lkl.sh` | Build the LKL (Linux Kernel Library) kernel used on-device. |
| `gx/build-pc.sh` | Build PC guest libraries and sysroot pieces (`libgxproc.so`, etc.); set `PC_OUT`. |
| `gx/build-nx.sh` | Full Switch `.nro` layout → `gx/dist-nx/switch/firefox-nx/firefox-nx.nro`. |
| `gx/launcher/` | Home screen / settings UI before Firefox starts. Borealis UI: `borealis_*.cpp`; shared C API: `launcher_*.c`, `launcher_api.h`. Legacy framebuffer UI: `main.c` (when Borealis is disabled). |
| `gx/guest/` | Guest-side glue (process, video, Vulkan, audio stubs). |
| `gx/lkl/` | LKL host integration (hostfs, kernel-related pieces). |
| `gx/tests/` | GX tests (often skipped locally with `NO_TESTS=1`). |

**Typical launch flow:** Borealis (or legacy) launcher writes launch args → same binary reloads as browser → LKL boots → Firefox runs inside the guest environment.

### `firefox/`

Firefox packaging for this port: `image/` prefs, `autoconfig/`, `build-firefox.sh` / related scripts, and `www/` HTML fixtures for manual testing in the browser.

### `scripts/`

Entry points maintainers use daily:

- `build-switch1.sh` — **original Switch (FirefoNX)**; checks devkitPro, `PC_OUT`, then runs `gx/build-nx.sh`.
- `build-nro.sh`, `build-lkl.sh`, `build-firefox-ext4.sh`, busybox helpers — supporting artifacts.
- `pc-test.sh`, `where-crash.sh` — debugging on PC or on-device stage logs.

### `nro/`

Minimal libnx program that boots LKL (`source/main.c`, `nx_exec.c`, `nx_host.c`). Useful reference for kernel threading/display constraints; the shipping build is orchestrated through `gx/`.

## Building (agent sanity check)

Full Switch 1 build from repo root (needs devkitPro **switch-dev**, LKL, and `PC_OUT`):

```bash
bash gx/build-lkl.sh && NO_TESTS=1 bash gx/build-pc.sh && bash scripts/build-switch1.sh
```

Output: `gx/dist-nx/switch/firefox-nx/firefox-nx.nro`.

Do not set `SWITCH2=1` for this fork’s primary target unless the task is explicitly about Switch 2 / Ounce tooling.

## Where to change things

| Goal | Start here |
|------|------------|
| Launcher UI, bookmarks, updates, SD paths | `gx/launcher/` (+ `borealis_resources/` for XML/i18n/assets) |
| Switch binary / link flags / dist layout | `gx/build-nx.sh`, `scripts/build-switch1.sh` |
| Guest behavior (graphics, process) | `gx/guest/` |
| Firefox defaults / policies | `firefox/image/`, `firefox/autoconfig/`, `firefox/gx-prefs.js` |
| CI / release automation | `.github/workflows/`, `scripts/ci-*.sh` |

## Writing style (commits, PRs, comments)

Keep prose **plain and short**. Do not overcomplicate:

- **Commit messages:** One line summary in imperative mood (`Fix bookmark save on exit`). Optional second line only if the why is non-obvious. No essays, no bullet novels, no “This commit…”.
- **PR descriptions:** What changed, why, and how to test — a few sentences or a tight bullet list. Skip filler (“In this PR we…”), architecture lectures, and AI disclaimers.
- **Code comments:** Explain non-obvious behavior or hardware/kernel constraints (see existing comments in `nro/source/main.c` for the right level). Do not restate what the code already says, and do not add comment banners on every edit.

Same rule for **issue comments** and review replies: be direct.

## Licenses

Multiple licenses apply (GPL-2.0, MPL-2.0, etc.). See [docs/licenses/README.md](docs/licenses/README.md). Respect upstream headers when copying or patching.