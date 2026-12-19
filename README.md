# svila

A Qt 6 style and GTK 3, GTK 4 and EFL themes with one look, between libadwaita and Breeze. No KDE Frameworks.

<a href="screenshots/svila.gif"><img src="screenshots/svila.gif" alt="svila" width="880"></a>

## Build

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build
```

Options:

- `SVILA_QT` (ON): Qt 6 style; `SVILA_WITH_XCB` (ON), `SVILA_QT_PLUGIN_DIR`.
- `SVILA_GTK` (OFF): GTK themes, needs `sassc` or `sass`; `SVILA_GTK_THEME_DIR`.
- `SVILA_EFL` (OFF): EFL themes, needs `edje_cc`; `SVILA_EFL_THEME_DIR`.

## Use

- Qt: pick svila in LXQt Appearance or qt6ct, or `-style svila`, `svila-light`, `svila-dark`.
- GTK: `GTK_THEME=svila`, `svila:dark` or `svila-dark`.
- EFL: `ELM_THEME=svila` or `svila-dark`.

## Configuration

Qt reads `~/.config/svila/svila.conf`, applied live:

```ini
[General]
ColorScheme=auto
AccentColor=#3584e4
Palette=system
Animations=false
```

## License

MIT
