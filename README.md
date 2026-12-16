# Tali (GTK 4)

**WARNING: Do not publish!**

> This is 100% (Claude Code) port of GNOME Tali. Not intended to be published on any software store. 

![Screenshot](https://raw.githubusercontent.com/sabriunal/claude-SwellFoop/e219f39bcd363e139e0b01a476525ecbeed4087c/data/screenshot.png)

---


An unofficial GTK 4 and libadwaita port of GNOME Tali, a poker-style dice
game. Throw the dice three times, holding back the ones you like, to make
the best possible hand. A variant with colored dice is also available.

Application ID: `io.github.sabriunal.claude-tali`

This port is not affiliated with the GNOME project and is maintained
separately from the upstream repository.

## Building

With Flatpak:

    flatpak run org.flatpak.Builder --user --install --force-clean build-dir io.github.sabriunal.claude-tali.yaml
    flatpak run io.github.sabriunal.claude-tali

With Meson (requires GTK ≥ 4.18, libadwaita ≥ 1.8, libgee and Vala;
libgnome-games-support is bundled as a subproject):

    meson setup _build
    meson compile -C _build
    meson test -C _build

## Credits

Based on GNOME Tali by Scott Heavner, Orest Zborowski, Geoff Buchan and
many contributors and translators. Licensed under the GNU General Public
License, version 2 or later.
