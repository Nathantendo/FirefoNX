<h1 align="center">  <br>
  <a href="https://github.com/Nathantendo/FirefoNX"><img src="gx/launcher/borealis_resources/img/firefox-logo.png" alt="FirefoNX" width="200"></a>
  <br>
  <b>FirefoNX</b>
  <br>
</h1>

<h4 align="center"><b>FirefoNX</b> is an open-source Nintendo Switch port of Firefox
<br>
Forked from <a href="https://github.com/shodowlo/firefox-ounce">Firefox Ounce</a>, but patched to run on the original switch.
<br>
<h2></h2>

> Notice:
> This project is **VERY** experimental and not everything is fully working yet.
> Once the project reaches a point to where everything is working, only then will a stable release be published.

## Screenshot Gallery
<p align="center">
    <img src="https://github.com/Nathantendo/FirefoNX/blob/main/assets/Homescreen.jpg" alt="FirefoNX screenshot">
</p>

## Installation

Download `firefox-nx.nro` from the latest CI run on the [Releases Page](https://github.com/Nathantendo/FirefoNX/releases), or Build a copy on your own device (see [Building](#building)) and install it with **`firefox.ext4`** under `sdmc:/switch/firefox-nx/`. The system image comes from [Nathantendo/firefox_ext4](https://github.com/Nathantendo/firefox_ext4/releases) or can be downloaded from the Github Actions runs. Additonally, you can download it with the in-app fetcher.

Start it from the hbmenu with a title that grants enough memory when possible for a better experience, a forwarder NSP is recommended if you're on emuMMC. Launching the app through applet mode will likely be unusable.

## Features

Firefox with tabs, HTTPS, add-ons, and profiles stored in **`profile.ext4`**. The launcher UI uses borealis. 
Widevine DRM streaming is not supported. Stability and performance vary — treat FirefoNX as experimental software.

## Building

From source (devkitPro **switch-dev**, LKL, and `PC_OUT`):

```bash
bash gx/build-lkl.sh && NO_TESTS=1 bash gx/build-pc.sh && bash scripts/build-switch1.sh
```

The outputted `.nro` file will be at: **`gx/dist-nx/switch/firefox-nx/firefox-nx.nro`** — copy that file and `firefox.ext4` to `sdmc:/switch/firefox-nx/`.

## License

Components in this tree use several licenses (GPL-2.0, MPL-2.0, and others). Full third-party texts live in [docs/licenses/](docs/licenses/README.md). Additionally licenses can be found in the About -> Open source licenses page of the homebrew nro.

Firefox is a trademark of the Mozilla Foundation. FirefoNX is not affiliated with Mozilla or Nintendo.

## Acknowledgements

[Firefox Ounce](https://github.com/shodowlo/firefox-ounce) by shodowlo — upstream foundation for this port.

[lkl-switch](https://github.com/mnnobre/lkl-switch), [Borealis](https://github.com/xfangfang/borealis), [Mozilla](https://mozilla.org), [Debian](https://debian.org), and [devkitPro](https://github.com/devkitPro)

## AI Disclaimer
This Project uses LLMs to assist in coding, not all of the written code is human-made.
