<h1 align="center">  <br>
  <a href="https://github.com/Nathantendo/FirefoNX"><img src="gx/launcher/borealis_resources/img/firefox_logo.png" alt="FirefoNX" width="200"></a>
  <br>
  <b>FirefoNX</b>
  <br>
</h1>

<h4 align="center"><b>FirefoNX</b> is open-source homebrew that runs Firefox on the original Nintendo Switch.
<br>
Forked from <a href="https://github.com/shodowlo/firefox-ounce">Firefox Ounce</a>, but patched to run on the original switch.
<br>
It has all the features of a standard Firefox installation — tabs, bookmarks, and extensions.</h4>

## Installation

Build or copy **`firefox-nx.nro`** (see [Building](#building)) and install it with **`firefox.ext4`** under `sdmc:/switch/firefox-nx/`. The system image comes from [Nathantendo/firefox_ext4](https://github.com/Nathantendo/firefox_ext4/releases) or can be downloaded from the Github Actions runs. Additonally, you can download it with the in-app fetcher.

Start it from the hbmenu with a title that grants enough memory when possible for a better experience.
## Features

Firefox with tabs, HTTPS, add-ons, and profiles stored in **`profile.ext4`**. A Borealis-style launcher provides browse, bookmarks, and settings; default controls map the right stick to the pointer and ZL/A to click.

Widevine DRM streaming is not supported. Stability and performance vary — treat the build as experimental software.

## Building

From source (devkitPro **switch-dev**, LKL, and `PC_OUT`):

```bash
bash gx/build-lkl.sh && NO_TESTS=1 bash gx/build-pc.sh && bash scripts/build-switch1.sh
```

The Switch 1 homebrew is **`gx/dist-nx/switch/firefox-nx/firefox-nx.nro`** — copy that to `sdmc:/switch/firefox-nx/`.

Optional maintainer source archive: `bash scripts/package-source-zip.sh` (writes under `releases/` when that directory exists in your tree).

## License

Components in this tree use several licenses (GPL-2.0, MPL-2.0, and others). See the in-app **About** tab and third-party directories for details.

Firefox is a trademark of the Mozilla Foundation. FirefoNX is not affiliated with Mozilla or Nintendo.

## Acknowledgements

[Firefox Ounce](https://github.com/shodowlo/firefox-ounce) by shodowlo — upstream foundation for this port.

[lkl-switch](https://github.com/mnnobre/lkl-switch), [Borealis](https://github.com/nefares/borealis), Mozilla, Debian, and devkitPro
