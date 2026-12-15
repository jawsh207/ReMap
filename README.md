<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/badges/icon-dark.png"/>
    <source media="(prefers-color-scheme: light)" srcset="docs/badges/icon-light.png"/>
    <img src="docs/badges/icon-light.png" width="150" alt="ReMap logo"/>
  </picture>
</p>

<div align="center">
<h1>ReMap</h1>
<h2>Open Google and Apple Maps links in an offline, private map app</h2>
</div>

---

ReMap is a fork of [CoMaps](https://codeberg.org/comaps/comaps), an offline
[OpenStreetMap](https://www.openstreetmap.org) app. "ReMap" means: we take links from other map
services and **remap** them to OpenStreetMap. ReMap targets Android; the iOS, macOS and Linux code
from CoMaps is still here for anyone who wants to build it, but it is not maintained or tested.

## What this fork adds

CoMaps opens `geo:`, `ge0.me`, `comaps.at` and OpenStreetMap links.
ReMap also opens **Google Maps** and **Apple Maps** links, and reads them on the device:

| Link from | Shape | Result in ReMap |
| --- | --- | --- |
| Google Maps | `https://www.google.com/maps/place/Name/@48.85,2.29,17z/data=!4m2!3d48.8583701!4d2.2944813` | Opens the place, with its name and zoom |
| Google Maps | `https://www.google.com/maps?q=48.8584,2.2945` | Opens the point, with its address |
| Google Maps | `https://maps.google.com/?q=48.8584,2.2945` | Opens the point, with its address |
| Google Maps | `https://www.google.com/maps/search/?api=1&query=48.8584,2.2945` | Opens the point, with its address |
| Google Maps | `https://www.google.com/maps/dir/?api=1&origin=...&destination=48.8584,2.2945` | Opens the destination, in either parameter order |
| Google Maps | `https://www.google.com/maps/place/Eiffel+Tower` (a name, no coordinates) | Searches the downloaded maps for the name |
| Google Maps | `https://www.google.com/maps/search/?api=1&query=Eiffel+Tower`, `?q=Eiffel+Tower` | Searches the downloaded maps |
| Google Maps | `https://www.google.com/maps/search/coffee/@48.85,2.29,15z` | Searches for "coffee" around that point |
| Google Maps | `https://www.google.de/maps/...` (country domains) | Same as `google.com` |
| Google Maps | `https://maps.app.goo.gl/...` (short link) | See [Short links](#short-links) |
| Apple Maps | `https://maps.apple.com/?ll=37.33182,-122.03118&z=15` | Opens the point, with its zoom and address |
| Apple Maps | `https://maps.apple.com/?ll=37.3349,-122.0090&q=Dropped+Pin` | Opens the point, named by `q=` |
| Apple Maps | `https://maps.apple.com/place?coordinate=37.3349,-122.0090&name=Apple+Park` | Opens the place, with its name |
| Apple Maps | `https://maps.apple.com/?daddr=37.3349,-122.0090` | Opens the destination, in either parameter order |
| Apple Maps | `https://maps.apple.com/?q=Apple+Park`, `?address=...`, `/directions?destination=Apple+Park` | Searches the downloaded maps |

When a link holds only coordinates, the place card shows the street address and the map object
at that point, taken from the downloaded maps (the nearest house within 200 m). When there is no
house nearby, the card shows the town and region instead, such as "Springfield, Illinois,
United States". No network request is made for any of this.

### Opening links in ReMap

Android sends Google and Apple links to their own apps or to the browser unless the user allows
ReMap to handle them: a verified App Link is not possible, because only Google and Apple can
publish the required `assetlinks.json` for their sites. On Android 12 and newer, **Settings →
Open map links in the app** opens the system screen where the map sites can be turned on, and
shows how many are on. On older Android versions, ReMap appears in the "Open with" chooser.

iPhones only let the site owner choose which app opens its links, so these links never reach
ReMap on iOS.

### Short links

Google Maps "Share" makes short links such as `https://maps.app.goo.gl/AbC123`. The link is only a
code; the place behind it is known only to Google's servers. The app itself never contacts Google:

- **By default**, ReMap explains this and offers to open the link in the browser. Sharing the full
  address from the browser back to ReMap then opens the place offline.
- **Optionally**, with **Settings → Privacy → Look up short links automatically** turned on,
  ReMap sends the short link, and nothing else, to the ReMap short-link relay. The relay asks
  Google for the full link and keeps no logs; ReMap then reads the full link offline. The built-in
  relay is `https://remap-relay.jawsh-aed.workers.dev`, and users can set their own address instead. The relay's code and deployment steps are in [jawsh207/remap-relay](https://github.com/jawsh207/remap-relay).
  If the lookup fails, ReMap falls back to the browser message.

## What this fork does not add

- **Place IDs** (`?cid=...`, `?lsp=...`, `?auid=...`). Only Google can turn these into a place.
- **Routes**. A route link opens its destination, not the full route.

## Other changes against CoMaps

- The ReMap name, icons (including the Android 13 themed icon) and store listings.
- No Google services: the option to use Google Play location services is gone for good.
- A privacy policy in the app (Settings → Privacy, and About), in [data/privacy.html](data/privacy.html).
- "Report a bug" opens a new GitHub issue with the app version, Android version, device and
  language filled in. After a crash, the logs go into a zip file that the user can share.
- Links point at this repository, and the CoMaps support addresses, donation menu and other
  CoMaps-only links are removed.
- Distances default to miles.
- OpenStreetMap edits are tagged `created_by=ReMap`.

## Code map

- `libs/ge0/geo_url_parser.{hpp,cpp}`: the Google and Apple Maps link parsing, including name-only
  links that become searches. Tests in `libs/ge0/ge0_tests/geo_url_tests.cpp` and
  `libs/map/map_tests/mwm_url_tests.cpp`.
- `libs/map/framework.cpp`, `libs/map/place_page_info.{hpp,cpp}`, `libs/map/bookmark_manager.cpp`:
  the offline address and town for a link point with no name. Tests in
  `libs/map/map_tests/address_tests.cpp`.
- `android/app/src/main/AndroidManifest.xml`: the intent filters for the Google and Apple hosts.
- `android/app/src/main/java/app/organicmaps/intent/`: short-link handling (`Factory.java`) and the
  relay lookup (`ShortLinkResolver.java`).

## Build and test

The build steps are the same as for CoMaps:

- Android: [docs/INSTALL.md](docs/INSTALL.md)
- Desktop and C++ tests: [docs/INSTALL_DESKTOP.md](docs/INSTALL_DESKTOP.md)
- Contribution rules: [docs/CONTRIBUTING.md](docs/CONTRIBUTING.md)

GitHub Actions runs the Android lint and builds (`android-check.yaml`) and the link tests
(`link-tests.yaml`: the C++ link and address tests) on every push and pull
request to `main`. The iOS check (`ios-check.yaml`) only runs when started by hand.

Everything else comes from CoMaps. ReMap follows upstream and takes its changes.

## Credits and license

ReMap is not affiliated with Google, Apple or the CoMaps project.
CoMaps is a fork of Organic Maps, which is based on MAPS.ME.

The code is licensed under the Apache License 2.0.
See [LICENSE](LICENSE), [NOTICE](NOTICE) and [data/copyright.html](data/copyright.html).
All map data is © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright).

- Upstream project: <https://codeberg.org/comaps/comaps>
- Upstream app: <https://www.comaps.app>
- Fork: <https://github.com/jawsh207/ReMap>
