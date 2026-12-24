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

<img src="fastlane/metadata/android/en-US/images/phoneScreenshots/1.png" width="200" alt="A Google Maps link to a point, opened with its address"> <img src="fastlane/metadata/android/en-US/images/phoneScreenshots/2.png" width="200" alt="The offline map"> <img src="fastlane/metadata/android/en-US/images/phoneScreenshots/3.png" width="200" alt="A Google Maps search link, searched offline"> <img src="fastlane/metadata/android/en-US/images/phoneScreenshots/4.png" width="200" alt="Settings, with Open map links in the app">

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

- Its own app ID, `app.remap.maps`, so it installs beside CoMaps.
- The ReMap name, icons (including the Android 13 themed icon) and store listings.
- No Google services: location always comes from Android itself, and the library CoMaps uses to reach
  Google Play services (microG's) isn't in the app.
- Android Auto is switched off, because it needs Google Play services on the phone.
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

## Releases

ReMap has its own app ID, `app.remap.maps`, so it installs beside CoMaps.

1. Raise the version in [version.txt](version.txt) and add a `## <version>` section at the top of
   [CHANGELOG.md](CHANGELOG.md) saying what's new. That section becomes the notes.
2. Run **Actions › Build release › Run workflow**. It builds the APK for 64-bit phones, signs it and
   publishes it as a GitHub release tagged `v<version>`. The version code comes from the date and the
   number of commits that day, so it goes up by itself. **Test only** tries all of it without
   publishing, using a throwaway key.

It needs two repository secrets (**Settings › Secrets and variables › Actions**):

| Secret | Value |
| --- | --- |
| `RELEASE_KEYSTORE_BASE64` | The release keystore as base64. Its key is called `remap` |
| `RELEASE_KEYSTORE_PASSWORD` | Its password, for both the store and the key |

Make the keystore once, on your own computer, and keep a backup: phones only accept updates signed
with the same key, so if it is lost, ReMap can't be updated.

```sh
keytool -genkeypair -keystore remap-release.jks -alias remap -keyalg RSA -keysize 4096 -validity 10000
base64 -w0 remap-release.jks
```

## Zapstore

ReMap is set up for [Zapstore](https://zapstore.dev), the Nostr app store. `zapstore.yaml` is
the listing: where releases come from (each GitHub release's signed `remap-release.apk` and its notes)
and the text the store shows.

Releases reach Zapstore through **Actions › Zapstore publish**, run from a phone after each
release. Zapstore won't take the same build twice, so changes to the listing go out with the next
release. It needs a signer app that holds your Nostr key, such as Amber or nsec.app:

1. In the signer, make a bunker connection and copy its `bunker://` link.
2. Here, under **Settings › Secrets and variables › Actions**, add it as a secret named
   `SIGN_WITH`. The same link works for every app and every run.
3. Open **Actions › Zapstore publish › Run workflow**, give your `npub` and run it. Keep the
   signer open: it asks you to approve the connection, within three minutes, then each
   signature.

The first run also claims the app for your key, signing Zapstore's claim with the release key
from this repository's secrets; the key never leaves the run. A claim lasts about two years.
The run builds Zapstore's own publishing tool, zsp, with one added file
(`.github/zapstore/ci_proof_signer.go`) that does that signing. A small patch beside it
(`zsp-signer.patch`) keeps a relay that is down from blocking the request to your signer. The listing shows on zapstore.dev a few minutes
after a run. **Dry run** checks everything (listing, APK, claim) without a signer and sends
nothing.

**Zapstore claim** does the claim alone, for the **Claim this app** button on zapstore.dev:
paste the message it asks you to sign into **Actions › Zapstore claim › Run workflow**, then
copy the `signature:` and `cert:` lines from the run's summary back into the claim dialog.

## Credits and license

ReMap is not affiliated with Google, Apple or the CoMaps project.
CoMaps is a fork of Organic Maps, which is based on MAPS.ME.

The code is licensed under the Apache License 2.0.
See [LICENSE](LICENSE), [NOTICE](NOTICE) and [data/copyright.html](data/copyright.html).
All map data is © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright).

- Upstream project: <https://codeberg.org/comaps/comaps>
- Upstream app: <https://www.comaps.app>
- Fork: <https://github.com/jawsh207/ReMap>
