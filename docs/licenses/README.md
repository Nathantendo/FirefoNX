# Third-party licenses

Full or upstream license texts for open-source components named in the in-app **About** tab (`gx/launcher/borealis_about.cpp`) and for additional libraries vendored under `third_party/borealis/`.

FirefoNX host code is under [GPL-2.0](../../LICENSE). This directory satisfies redistribution notice requirements for linked and bundled dependencies where copies are kept here.

## About tab components

| Component | SPDX / license (verified) | File in this directory | How we verified |
|-----------|---------------------------|-------------------------|-----------------|
| FirefoNX host | GPL-2.0-only | `gpl-2.0.txt` | Matches repository root `LICENSE` |
| Mozilla Firefox ESR | MPL-2.0 | `mpl-2.0.txt` | [Mozilla MPL 2.0](https://www.mozilla.org/MPL/2.0/) |
| Linux kernel (LKL) | GPL-2.0-only | `gpl-2.0.txt` | Linux kernel; built via `gx/build-lkl.sh` |
| libnx | ISC | `libnx-isc.txt` | [switchbrew/libnx `LICENSE.md`](https://github.com/switchbrew/libnx/blob/master/LICENSE.md) |
| devkitPro toolchain | Mixed (per package) | *(see libnx row; toolchain packages vary)* | devkitPro distribution metadata |
| Borealis | Apache-2.0 | `borealis-apache-2.0.txt` | `third_party/borealis/LICENSE` |
| Mesa 3D | MIT (core); per-file SPDX in upstream | `mesa-mit.txt` | Mesa `licenses/MIT` (core library) |
| FreeType | FTL **or** GPL-2.0-or-later (dual) | `freetype-ftl.txt` | FreeType `LICENSE.TXT` |
| libjpeg-turbo | IJG **and** BSD-3-Clause (context-dependent) | `libjpeg-turbo-bsd.txt` | Upstream `LICENSE.md` |
| zlib | Zlib | `zlib.txt` | [madler/zlib `LICENSE`](https://github.com/madler/zlib) |
| GLFW | Zlib | `glfw-zlib-libpng.txt` | [GLFW `LICENSE.md`](https://github.com/glfw/glfw) |
| Yoga Layout | MIT | `yoga-mit.txt` | `third_party/borealis/library/lib/extern/yoga/LICENSE` |
| NanoVG | Zlib | `nanovg-zlib.txt` | `third_party/borealis/library/lib/extern/nanovg/LICENSE` |
| {fmt} | MIT | `fmt-mit.txt` | `third_party/borealis/library/lib/extern/fmt/LICENSE` |
| libromfs | MIT | `libromfs-mit.txt` | `third_party/borealis/library/lib/extern/libromfs/LICENSE` |
| tweeny | MIT | `tweeny-mit.txt` | `third_party/borealis/library/lib/extern/tweeny/LICENSE` |
| Material Icons | Apache-2.0 | `material-icons-apache-2.0.txt` | `third_party/borealis/resources/material/LICENSE.txt` |

### License verification notes

- **libnx**: The About tab previously labeled this only as “Nintendo Switch homebrew SDK”; upstream **libnx** is under the **ISC License** (`libnx-isc.txt`). devkitPro packages may include other licenses (GPL-3.0 for some tools, etc.).
- **Mesa 3D**: Drivers and utilities in a full Mesa tree use additional SPDX identifiers (MIT, BSD, Apache-2.0, etc.). FirefoNX uses Mesa via the Switch portlibs build; the core Mesa library license is MIT (`mesa-mit.txt`).
- **libjpeg-turbo**: “BSD-style” in the UI is accurate; upstream documents both the **IJG License** and **Modified BSD (3-clause)** — see `libjpeg-turbo-bsd.txt`.
- **FreeType**: Dual-license **FTL** or **GPL-2.0+**; full terms are in `freetype-ftl.txt`.
- **Firefox / Debian guest**: Packages inside the `firefox.ext4` image may include works beyond MPL-2.0; see [Debian sources](https://sources.debian.org/) for per-package licenses.

## Additional Borealis vendored libraries

These are not separate rows in the About UI but are linked through Borealis:

| Library | SPDX | File |
|---------|------|------|
| switch-libpulsar | MIT | `switch-libpulsar-mit.md` |
| nanovg-vulkan | Zlib | Same terms as `nanovg-zlib.txt` (Mikko Mononen) |

## Updating

When adding a dependency to the About list or vendoring a new library under `third_party/`, add or refresh the matching file here and update this table. Prefer copying the upstream `LICENSE` verbatim when it is already in the tree.