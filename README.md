<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/badges/logo.svg"/>
    <source media="(prefers-color-scheme: light)" srcset="docs/badges/logo-light.svg"/>
    <img src="docs/badges/logo-light.svg" width="150" alt="Remap logo"/>
  </picture>
</p>

<div align="center">
<h1>Remap</h1>
<h2>Open Google and Apple Maps links in an offline, private map app</h2>
</div>

---

Remap is a fork of [CoMaps](https://codeberg.org/comaps/comaps), an offline
[OpenStreetMap](https://www.openstreetmap.org) app for Android, iOS, macOS and Linux.
"Remap" means: we take links from other map services and **remap** them to OpenStreetMap.

## What this fork adds

CoMaps opens `geo:`, `ge0.me`, `comaps.at` and OpenStreetMap links.
Remap also opens **Google Maps** and **Apple Maps** links:

| Link from | Shape | Result in Remap |
| --- | --- | --- |
| Google Maps | `https://www.google.com/maps/place/Name/@48.85,2.29,17z/data=!4m2!3d48.8583701!4d2.2944813` | Opens the place, with its name and zoom |
| Google Maps | `https://www.google.com/maps?q=48.8584,2.2945` | Opens the point |
| Google Maps | `https://maps.google.com/?q=48.8584,2.2945` | Opens the point |
| Google Maps | `https://www.google.com/maps/search/?api=1&query=48.8584,2.2945` | Opens the point |
| Google Maps | `https://www.google.com/maps/dir/?api=1&destination=48.8584,2.2945` | Opens the destination |
| Google Maps | `https://www.google.de/maps/...` (country domains) | Same as `google.com` |
| Apple Maps | `https://maps.apple.com/?ll=37.33182,-122.03118&z=15` | Opens the point, with its zoom |
| Apple Maps | `https://maps.apple.com/place?coordinate=37.3349,-122.0090&name=Apple+Park` | Opens the place, with its name |
| Apple Maps | `https://maps.apple.com/?daddr=37.3349,-122.0090` | Opens the destination |

The app shows its normal "Open with" chooser. A verified App Link is not possible:
Google and Apple do not publish the required `assetlinks.json` for us.

## What this fork does not add

- **Short links** (`maps.app.goo.gl/...`, `goo.gl/maps/...`). These need a network
  request to find the real link. Remap stays offline and does not send your links
  to a server.
- **Place IDs** (`?cid=...`, `?lsp=...`, `?auid=...`). These need a network request too.
- **Routes**. A route link opens one point, not the full route.
- **Text search links** (`https://www.google.com/maps?q=cafe+paris`). Remap opens a
  point, not a web search. Use the built-in search of the app.

## Build

The build steps are the same as for CoMaps:

- Android: [docs/INSTALL.md](docs/INSTALL.md)
- Contribution rules: [docs/CONTRIBUTING.md](docs/CONTRIBUTING.md)

## Changes against CoMaps

- `libs/ge0/geo_url_parser.{hpp,cpp}`: new `GoogleMapsParser`, Apple Maps labels, and
  the `query=`, `coordinate=`, `origin=` and `destination=` parameters.
- `libs/ge0/ge0_tests/geo_url_tests.cpp`: tests for the new shapes.
- `android/sdk/src/main/AndroidManifest.xml`: the intent filters for the Google and
  Apple hosts. The Android manifest merger adds them to the `SplashActivity` that the
  app module declares. This keeps the big app manifest untouched.
- `android/app/src/main/res`: the Remap launcher icon. Light and dark tiles are in
  `docs/badges/logo-light.svg` and `docs/badges/logo.svg`.

Everything else comes from CoMaps. Remap follows upstream and takes its changes.

## Credits and license

Remap is not affiliated with Google, Apple or the CoMaps project.
CoMaps is a fork of Organic Maps, which is based on MAPS.ME.

The code is licensed under the Apache License 2.0.
See [LICENSE](LICENSE), [NOTICE](NOTICE) and [data/copyright.html](data/copyright.html).
All map data is © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright).

- Upstream project: <https://codeberg.org/comaps/comaps>
- Upstream app: <https://www.comaps.app>
- Fork: <https://github.com/jawsh207/ReMap>
