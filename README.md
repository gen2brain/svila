# svila

A Qt 6 Widgets style, between libadwaita and Breeze. It depends on Qt 6 Widgets only, with optional libxcb for
compositing detection on X11.

![Light](gallery/svila-light.png)
![Dark](gallery/svila-dark.png)

## Build

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build
```

Options: `SVILA_WITH_XCB` (ON on Linux and BSD), `SVILA_BUILD_GALLERY` (OFF), `SVILA_QT_PLUGIN_DIR` (Qt's plugin
directory by default).

## Use

Pick svila in LXQt Appearance or qt6ct, or run an application with `-style svila` or `QT_STYLE_OVERRIDE=svila`.
`svila-light` and `svila-dark` force a scheme.

## Configuration

`~/.config/svila/svila.conf`, applied live:

```ini
[General]
ColorScheme=auto
AccentColor=#3584e4
Palette=system
Animations=false
```

`ColorScheme` is `auto`, `light` or `dark`. `Palette=system` keeps the platform theme's colors instead of svila's.

## License

MIT
