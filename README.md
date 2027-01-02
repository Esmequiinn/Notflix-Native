# Notflix Samsung Native

[Español](README.es.md)

**Notflix nativa** is a version of [Nuvio Native Legacy](https://github.com/iqui27/nuvio-native-legacy) with an interface inspired by [Notflix](https://github.com/DaoeZ/notflix) (the Nuvio fork by DaoeZ), for Samsung Tizen TVs.

Under the hood it is the same native C app (SDL2 + OpenGL ES) that uses the TV's player, with the same account, add-ons and settings as Nuvio. What changes is the look: home, title details, search, My list, calendar, collections, profiles and player redesigned taking the Notflix interface as inspiration.

It is a **personal, unofficial project**, made for personal use on Samsung Tizen TVs. It is inspired by the [Notflix](https://github.com/DaoeZ/notflix) project (DaoeZ) and uses [Nuvio Native Legacy](https://github.com/iqui27/nuvio-native-legacy) as its base, which in turn comes from [Nuvio](https://github.com/NuvioMedia). It is not affiliated with, associated with or endorsed by any of them; all credit belongs to their authors.

<p align="center">
  <a href="https://github.com/Esmequiinn/Notflix-Native/releases/latest"><strong>Download the latest version</strong></a>
</p>

## Screenshots

<p align="center">
  <img src="docs/screenshots/inicio-destacado.jpg" alt="Home with featured title" width="49%">
  <img src="docs/screenshots/inicio.jpg" alt="Home" width="49%">
</p>
<p align="center">
  <img src="docs/screenshots/ficha.jpg" alt="Title page" width="49%">
  <img src="docs/screenshots/buscar.jpg" alt="Search" width="49%">
</p>


## What's different from Nuvio Legacy

- **Top bar** with Search, Home, My list, Calendar and Settings, and the profile on the left.
- **Home** with a full-screen featured title, poster rows and a preview as you move across titles.
- **Title page** with a large backdrop, logo, info, cast, seasons and episodes in cards, and "More like this".
- **Search** with an on-screen keyboard, recent searches and physical keyboard support.
- **My list, calendar and collections** in a grid, with centered tabs.
- **Title menu** (hold OK) to save, mark as watched and more.
- **Profile selector** and **player** with redesigned controls and hints.
- **Settings** with the same Nuvio options, organized into panels.

## Install

Each release publishes two `.tpk` packages. Pick the one for your TV:

| TV (year) | Tizen | File |
| --- | --- | --- |
| 2018–2020 | 4.0 – 5.5 | `Notflix-X.Y.Z-NuvioTpk40.tpk` |
| 2024 onward | 8 – 9 | `Notflix-X.Y.Z-NuvioTpk.tpk` |

The first time, install it with [Apps2Samsung](https://github.com/Apps2Samsung/Apps2Samsung). After that the app notifies you when a new version is available and updates itself from the TV.

Tested mainly on a Samsung UN32T4300 (Tizen 5.5).

## Notice

Notflix nativa is a personal, non-profit, hobby project for use on the author's own Samsung TVs. It is not an official product and has no backing, affiliation or association with Notflix (DaoeZ), NuvioMedia, Nuvio or the authors of Nuvio Native Legacy. It takes inspiration from the Notflix project and is based on Nuvio Native Legacy, and credit for each belongs to its authors. It does not distribute any content: it is only an interface that uses the account, add-ons and settings each person configures. Any trademarks, logos and content that appear belong to their owners.

## Based on and inspired by

- [Notflix](https://github.com/DaoeZ/notflix) (DaoeZ), the Nuvio fork whose interface inspired this version.
- [Nuvio Native Legacy](https://github.com/iqui27/nuvio-native-legacy), the native Nuvio client for TVs and the base of this project.
- [Nuvio](https://github.com/NuvioMedia), the original project.

## License

[GNU General Public License v3.0](LICENSE), same as the project it comes from.

"Nuvio" and its logo belong to their original authors, and "Notflix" to its own. The images downloaded while using the app (TMDB, Trakt, add-ons) belong to their owners.
