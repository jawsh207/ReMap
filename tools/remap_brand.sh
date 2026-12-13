#!/usr/bin/env bash
# Replace the CoMaps name and icon in the desktop build, the iOS build and the
# store listing texts with the ReMap ones. Package ids, URL schemes and file
# names stay as they are: they are install identity, not displayed text.
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"

REPO_URL="https://github.com/jawsh207/ReMap"
REPO_HOST="github.com/jawsh207/ReMap"
CONTACT_EMAIL="76641448+jawsh207@users.noreply.github.com"

# sed -i would turn a symlink into a copy, so always edit the real file.
resolve() {
  local path
  for path in "$@"; do readlink -f "$path"; done | sort -u
}

# 1. Links to the CoMaps project pages, then the bare host names, then the name.
link_sed=(
  -e "s#https://codeberg\.org/comaps/comaps/issues#${REPO_URL}/issues#g"
  -e "s#https://codeberg\.org/comaps/comaps/src/branch/main/#${REPO_URL}/blob/main/#g"
  -e "s#https://codeberg\.org/comaps/comaps#${REPO_URL}#g"
  -e "s#https://codeberg\.org/comaps#${REPO_URL}#g"
  -e "s#https://www\.comaps\.app#${REPO_URL}#g"
  -e "s#https://comaps\.app#${REPO_URL}#g"
  -e "s#codeberg\.org/comaps#${REPO_HOST}#g"
  -e "s#\([^a-z]\)comaps\.app#\1${REPO_HOST}#g"
)

# Text that a user can read.
text_files=(
  packaging/app.comaps.comaps.metainfo.xml
  qt/main.cpp
  qt/mainwindow.cpp
  qt/CMakeLists.txt
  qt/res/linux/app.comaps.comaps.desktop
  data/welcome.html
  data/copyright.html
  data/faq.html
  android/app/src/google/play/contact-website.txt
  android/app/src/fdroid/play/contact-website.txt
)

listing_files=()
while IFS= read -r path; do listing_files+=("$path"); done < <(
  find android/app/src/google/play/listings android/app/src/fdroid/play/listings \
    iphone/metadata iphone/Maps/LocalizedStrings -name '*.txt' -o -name '*.strings' | sort
)

mapfile -t all_text < <(resolve "${text_files[@]}" "${listing_files[@]}")

sed -i "${link_sed[@]}" "${all_text[@]}"

# The fork has no web site pages, so keep only paths that exist on the fork.
perl -pi -e "s{(github\\.com/jawsh207/ReMap)/(?!(?:issues|blob|releases|raw|tree|commit|pulls)(?:[/\\\"?<>]|\$))[^\\\"\\s<>]*}{\$1}g" "${all_text[@]}"

# The desktop store entry lists screenshots hosted on the old site. The fork
# has none yet, so drop the block instead of pointing at a dead image.
perl -0pi -e 's{\n  <screenshots>.*?</screenshots>}{}s' packaging/app.comaps.comaps.metainfo.xml

sed -i -e 's/CoMaps/ReMap/g' -e 's/Codeberg/GitHub/g' "${all_text[@]}"

# Store keyword lists use the lower case name.
mapfile -t keyword_files < <(find iphone/metadata -name keywords.txt -exec readlink -f {} + | sort -u)
sed -i 's/\bcomaps\b/remap/g' "${keyword_files[@]}"

# The App Store privacy link would be a dead page on the fork.
mapfile -t privacy_files < <(find iphone/metadata -name privacy_url.txt -exec readlink -f {} + | sort -u)
sed -i "s#${REPO_URL}/privacy#${REPO_URL}#" "${privacy_files[@]}"

# 2. Names that the code sets, not text files.
sed -i 's/CoMaps/ReMap/g' \
  iphone/Maps/CoMaps.plist \
  android/sdk/src/main/cpp/app/organicmaps/sdk/editor/Editor.cpp

# The name under the iOS icon. The bundle and module names stay, because the
# Xcode scheme and the tests refer to them.
sed -i -E 's/^([[:space:]]*INFOPLIST_KEY_CFBundleDisplayName = )CoMaps;/\1ReMap;/' \
  iphone/Maps/Maps.xcodeproj/project.pbxproj

# 3. Contact details and funding must not point at the CoMaps project.
printf '%s\n' "$CONTACT_EMAIL" > android/app/src/google/play/contact-email.txt
printf '%s\n' "$CONTACT_EMAIL" > android/app/src/fdroid/play/contact-email.txt
printf 'github: [jawsh207]\n' > .github/FUNDING.yml

# 4. Icon files. Needs Pillow. Skipped only for a text-only dry run.
if [ "${SKIP_ICONS:-0}" != "1" ]; then
  python3 tools/remap_icons.py
fi

echo "ReMap brand applied."
