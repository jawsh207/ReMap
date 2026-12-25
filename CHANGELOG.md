# Changelog

What changed in each ReMap release, newest first. Each section becomes that release's notes.

## 0.1.2

- The app icon now takes the shape your launcher uses, such as a circle or a rounded square, instead of showing a tile inside that shape. The map and pin are a little larger, and themed icons on Android 13 and up match.

## 0.1.1

- Removed a leftover library for reaching Google Play services. ReMap never used it to find your location, but app scanners could report it. Location works as before, from Android itself.
- Android Auto is switched off. It needs Google Play services on the phone, and generally only accepts apps installed from Google Play.

## 0.1.0

The first release.

- Opens Google Maps and Apple Maps links in an offline map, read on your phone without asking Google or Apple.
- Shows the street address or town for links that only hold a point, and searches your downloaded maps for links that only hold a name.
- Google short links (maps.app.goo.gl) open through your browser. You can turn on automatic lookup through the ReMap relay in Settings › Privacy.
- Everything else comes from CoMaps: offline OpenStreetMap maps, search, directions, hiking and cycling maps, bookmarks and track recording.
- ReMap has its own app ID, so it installs beside CoMaps. On Android 12 and up, choose which map links it opens in Settings › Open map links in the app.
