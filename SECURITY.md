## Reporting Vulnerabilities
You can report a security vulnerability by creating an issue

## Verifying a download

ReMap releases are signed with ReMap's own key, not CoMaps'. The app ID is `app.remap.maps`. Each
release on GitHub lists the SHA-256 fingerprint of its signing certificate in its notes; it is the
same for every release. Check an APK against it with
[apksigner](https://developer.android.com/studio/command-line/apksigner#usage-verify) or
[AppVerifier](https://github.com/soupslurpr/AppVerifier).
