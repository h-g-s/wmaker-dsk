# wmaker-dsk

**A more comfortable everyday desktop, built on Window Maker.**

wmaker-dsk is a fork of the actively maintained
[wmaker-crm project](https://github.com/crmafra/wmaker). It develops Window
Maker as a more usable desktop environment while keeping the qualities that
make it distinctive: a small footprint, speed, stability, and its own
recognizable character.

Window Maker is an X11 window manager, not a complete desktop suite. wmaker-dsk
builds on that focused foundation and improves the tools and interactions around
it.

![The wmaker-dsk desktop, showing multiple Window Maker configuration tools](docs/assets/wmaker-dsk-screenshot.png)

## What we're working on

- **A more capable WINGs toolkit.** Better keyboard focus and copy-and-paste
  support make WINGs applications easier to use. Larger font settings can help
  on high-density displays; comprehensive widget scaling is still an area of
  ongoing work.
- **Multi-monitor plug and play.** Display hot-plug behavior and a dedicated
  monitor configuration tool make it easier to arrange and manage multiple
  screens.
- **Desktop integration.** Window Maker can find icons in GTK icon themes,
  supports themes, and can populate menus with dynamically discovered
  applications. We want these familiar desktop conventions to work naturally
  without adding unnecessary weight.
- **The Window Maker experience.** Preserve its fast, lightweight workflow,
  distinctive look, and stability while making it more approachable for daily
  use.

## Tools in action

### Monitor layout

![WPrefs.app arranging three displays, with primary-monitor selection](docs/assets/wmMonlayout.png)

### Wallpaper selection

![WPrefs.app browsing wallpapers and previewing one for a display](docs/assets/wmWalpaper.png)

## Build from source

wmaker-dsk uses the Autotools build system. See
[`INSTALL-WMAKER`](INSTALL-WMAKER) for prerequisites and configuration options.

```sh
./autogen.sh   # only if configure is not already present
./configure
make
```

Run the test suite with `make check` after building.

## Project links

- [Project website](https://h-g-s.github.io/wmaker-dsk/)
- [Source code](https://github.com/h-g-s/wmaker-dsk)
- [wmaker-crm upstream](https://github.com/crmafra/wmaker)
- [Installation and configuration guide](INSTALL-WMAKER)
- [License](COPYING)

## Contributing

Bug reports, ideas, and contributions are welcome through the
[GitHub issue tracker](https://github.com/h-g-s/wmaker-dsk/issues). For issues
that also affect the upstream Window Maker project, please check its
[issue tracker](https://github.com/crmafra/wmaker/issues) as well.
