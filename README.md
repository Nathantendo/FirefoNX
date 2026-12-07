<h1 align="center">  <br>
  <a href="https://github.com/Nathantendo/FirefoNX"><img src="gx/launcher/borealis_resources/img/firefox_logo.png" alt="FirefoNX" width="200"></a>
  <br>
  <b>FirefoNX</b>
  <br>
</h1>

<h4 align="center"><b>FirefoNX</b> is an open-source Nintendo Switch port of Firefox
<br>
Forked from <a href="https://github.com/shodowlo/firefox-ounce">Firefox Ounce</a>, but patched to run on the original switch.
<br>

## Installation

Download `firefox-nx.nro` and **`firefox.ext4`** from the [Releases Page](https://github.com/Nathantendo/FirefoNX/releases) (pre-releases included), or build the NRO yourself (see [Building](#building)). Place both files under `sdmc:/switch/firefox-nx/`. The published **`firefox.ext4`** is the pinned [Firefox Ounce v0.1.0](https://github.com/shodowlo/firefox-ounce/releases/tag/v0.1.0) Linux root image (`firefox-full.ext4`), which is what works on Switch hardware with this NRO. If the image is missing, the in-app fetcher downloads it from the same FirefoNX release assets.

Start it from the hbmenu with a title that grants enough memory when possible for a better experience, a forwarder NSP is recommended if you're on emummc.
## Features

Firefox with tabs, HTTPS, add-ons, and profiles stored in **`profile.ext4`**. A Borealis-style launcher provides browse, bookmarks, and settings; default controls map the right stick to the pointer and ZL/A to click.

Widevine DRM streaming is not supported. Stability and performance vary — treat FirefoNX as experimental software.

## Building

From source (devkitPro **switch-dev**, LKL, and `PC_OUT`):

```bash
bash gx/build-lkl.sh && NO_TESTS=1 bash gx/build-pc.sh && bash scripts/build-switch1.sh
```

To assemble `firefox.ext4` yourself (experimental; the release image is vendored from Firefox Ounce):

```bash
NO_TESTS=1 bash gx/build-pc.sh && bash scripts/build-firefox-ext4.sh --install-deps --build-local
```

The outputted `.nro` file will be at: **`gx/dist-nx/switch/firefox-nx/firefox-nx.nro`** — copy that file and `firefox.ext4` to `sdmc:/switch/firefox-nx/`.

## License

Components in this tree use several licenses (GPL-2.0, MPL-2.0, and others). See the in-app **About** tab and third-party directories for details.

Firefox is a trademark of the Mozilla Foundation. FirefoNX is not affiliated with Mozilla or Nintendo.

## Acknowledgements

[Firefox Ounce](https://github.com/shodowlo/firefox-ounce) by shodowlo — upstream foundation for this port.

[lkl-switch](https://github.com/mnnobre/lkl-switch), [Borealis](https://github.com/xfangfang/borealis), [Mozilla](https://mozilla.org), [Debian](https://debian.org), and [devkitPro](https://github.com/devkitPro)

## AI Disclaimer
This Project uses LLMs to assist in coding, not all of the written code is human-made.
