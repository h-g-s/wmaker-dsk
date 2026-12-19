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

![The wmaker-dsk desktop with monitor and font configuration, icon chooser, file manager, terminal, and editor windows open](docs/assets/wmaker-desktop-4.png)

## What we're working on

- **Multi-monitor plug and play.** Display hot-plug behavior and a dedicated
  monitor configuration tool make it easier to arrange and manage multiple
  screens.
- **Desktop integration.** WPrefs configures icon and pixmap search paths,
  including GTK icon-theme search. The improved icon chooser searches across
  sources and previews icons; dynamically generated menus can add application
  entries. Window Maker themes remain supported without adding unnecessary
  weight.
- **A more capable WINGs toolkit.** Better keyboard focus and copy-and-paste
  support make WINGs applications easier to use. Several panels now scale
  layout dimensions with the configured system font metrics, helping larger
  fonts work well on high-density displays; coverage continues to expand.
- **The Window Maker experience.** Preserve its fast, lightweight workflow,
  distinctive look, and stability while making it more approachable for daily
  use.

## Window overview

Find and switch between windows or close them directly from their previews,
with your configured Window Maker titlebars and font.

![Window overview showing five open applications with themed titlebars and close buttons](docs/assets/window-overview.png)

## Tools in action

### Monitor layout

![WPrefs.app arranging three displays, with primary-monitor selection](docs/assets/wmMonlayout.png)

### Wallpaper selection

![WPrefs.app browsing wallpapers and previewing one for a display](docs/assets/wmWalpaper.png)

### Icon discovery

WPrefs can configure icon search paths and GTK icon-theme lookup, then search
those sources and preview icons in the improved icon chooser.

<table>
  <thead>
    <tr>
      <th>Icon search paths</th>
      <th>Icon chooser and previews</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td><img src="docs/assets/wmsearchpath.png" width="440" alt="WPrefs Search Path Configuration with icon and pixmap paths and GTK icon-theme search enabled"></td>
      <td><img src="docs/assets/wmIconChooser.png" width="440" alt="Improved WPrefs icon chooser showing icon sources, categories, and previews"></td>
    </tr>
  </tbody>
</table>

### Autostart applications

WPrefs can configure startup commands, order, enabled state, priority, delay,
and whether an already running application should be relaunched.

![WPrefs Autostart Preferences with ordered commands, priority, start delay, and relaunch settings](docs/assets/wmAutoStart.png)

## WINGs in action

These are direct screenshots from a small demo application built and run with
the project's WINGs library. The same text field, buttons, popup, list, slider,
progress bar, and color well are shown with `DefaultFontSize` set to 11 (the
repository default), 14, and 17. The demo uses WINGs' font-metric layout
helpers; applications need to use those helpers to scale their layouts.

<table>
  <thead>
    <tr>
      <th>DefaultFontSize = 11</th>
      <th>DefaultFontSize = 14</th>
      <th>DefaultFontSize = 17</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td><img src="docs/assets/wings-widgets-11.png" width="250" alt="WINGs widget gallery with DefaultFontSize set to 11"></td>
      <td><img src="docs/assets/wings-widgets-14.png" width="318" alt="The same WINGs widget gallery with DefaultFontSize set to 14"></td>
      <td><img src="docs/assets/wings-widgets-17.png" width="376" alt="The same WINGs widget gallery with DefaultFontSize set to 17"></td>
    </tr>
  </tbody>
</table>

The focus ring below is also captured from the running WINGs app: Tab moves it
between the Details, Cancel, and Apply buttons.

![WINGs keyboard focus ring moving between the Details, Cancel, and Apply buttons](docs/assets/wings-keyboard-focus.gif)

## About the project

I'm the [maintainer](https://github.com/h-g-s), and I've used Window Maker
daily for more than 20 years and made a few small contributions to it over the
years. wmaker-dsk is a fork of the actively maintained
[wmaker-crm project](https://github.com/crmafra/wmaker), with a focus on
making the desktop more comfortable while preserving Window Maker's character.

I'm using LLMs to accelerate improvements I've wanted for years. Contributions
from humans and bots are very welcome; contributions should be tested and
reviewed.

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
