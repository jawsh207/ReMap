#!/usr/bin/env bash
# Store screenshots of ReMap, run on an emulator by .github/workflows/screenshots.yaml:
#   bash tools/android/screenshots.sh path/to/app.apk
# Goes through the first start as a person would, downloads the map of Monaco (a small one), then
# opens Google and Apple Maps links and walks through search and the settings, saving each screen as
# a PNG in $RUNNER_TEMP/shots. Steps that don't work are skipped with a warning.
set -u
APK=$1
OUT=${RUNNER_TEMP:-/tmp}/shots
mkdir -p "$OUT"
DUMP=/sdcard/ui.xml
N=0

# Prints the centre of an on-screen element as "x y". Ways to name it:
#   find_node TEXT                    text or description is exactly TEXT (the first one)
#   find_node containing TEXT         text contains TEXT
#   find_node last TEXT               the last element that is exactly TEXT
#   find_node below ANCHOR TEXT       the first TEXT lower on screen than ANCHOR
#   find_node matching REGEX          text or description matches REGEX, ignoring case
# A screen that is still animating can make the dump fail, so it tries three times.
find_node() {
  local try
  for try in 1 2 3; do
    if adb shell uiautomator dump "$DUMP" > /dev/null 2>&1 && adb exec-out cat "$DUMP" > "$OUT/ui.xml" 2> /dev/null; then
      python3 - "$OUT/ui.xml" "$@" <<'PY' && return 0
import re, sys, xml.etree.ElementTree as ET
args = sys.argv[2:]
mode = args[0] if args[0] in ("containing", "last", "below", "matching") and len(args) > 1 else "exact"
if mode != "exact":
    args = args[1:]
try:
    nodes = list(ET.parse(sys.argv[1]).iter("node"))
except ET.ParseError:
    sys.exit(1)
def box(n):
    m = re.findall(r"\d+", n.get("bounds", ""))
    return tuple(map(int, m)) if len(m) == 4 else None
def named(n, t):
    return t in (n.get("text"), n.get("content-desc"))
hits = []
floor = -1
if mode == "below":
    anchor = next((box(n) for n in nodes if named(n, args[0]) and box(n)), None)
    if anchor is None:
        sys.exit(1)
    floor, args = anchor[3], args[1:]
for n in nodes:
    b = box(n)
    if not b or b[1] < floor:
        continue
    if mode == "matching":
        hit = any(re.search(args[0], v or "", re.I) for v in (n.get("text"), n.get("content-desc")))
    elif mode == "containing":
        hit = args[0] in (n.get("text") or "")
    else:
        hit = named(n, args[0])
    if hit:
        hits.append(b)
if not hits:
    sys.exit(1)
x1, y1, x2, y2 = hits[-1] if mode == "last" else hits[0]
print((x1 + x2) // 2, (y1 + y2) // 2)
PY
    fi
    sleep 1
  done
  return 1
}

# Scrolls down until find_node's arguments are on screen (up to eight swipes).
scroll_to() {
  local i
  for i in 1 2 3 4 5 6 7 8; do
    find_node "$@" > /dev/null && return 0
    adb shell input swipe 540 1700 540 900 400
    sleep 1
  done
  echo "::warning title=Screenshots::Couldn't find \"$*\" after scrolling."
  return 1
}

# Taps what find_node finds; says so either way.
tap() {
  local at
  if at=$(find_node "$@"); then
    adb shell input tap $at
    echo "Tapped: $*"
    return 0
  fi
  echo "::warning title=Screenshots::Couldn't find \"$*\" on screen; skipped that step."
  return 1
}

# Saves the screen as the next numbered picture, named after what it shows.
shot() {
  demo_mode # again each time: once at the start doesn't always stick
  sleep 1
  N=$((N + 1))
  local file
  file=$(printf '%s/%02d-%s.png' "$OUT" "$N" "$1")
  adb exec-out screencap -p > "$file"
  echo "Saved $(basename "$file")"
}

# A tidy status bar, as in store pictures: full battery and signal, no notification icons. The
# clock is left real, so it agrees with any time the app shows.
demo_mode() {
  adb shell settings put global sysui_demo_allowed 1
  adb shell am broadcast -a com.android.systemui.demo -e command enter > /dev/null
  adb shell am broadcast -a com.android.systemui.demo -e command battery -e level 100 -e plugged false > /dev/null
  adb shell am broadcast -a com.android.systemui.demo -e command network -e wifi show -e level 4 > /dev/null
  adb shell am broadcast -a com.android.systemui.demo -e command network -e mobile show -e datatype none -e level 4 > /dev/null
  adb shell am broadcast -a com.android.systemui.demo -e command notifications -e visible false > /dev/null
}

# Grants every runtime permission the app asks for, so no permission prompts get in the way.
grant_all() {
  for p in $(adb shell dumpsys package "$1" | sed -n '/requested permissions:/,/install permissions:/p' | grep -o 'android\.permission\.[A-Z_]*\|com\.android\.voicemail\.permission\.[A-Z_]*' | sort -u); do
    adb shell pm grant "$1" "$p" > /dev/null 2>&1 || true
  done
}

# Puts the keyboard away if one is showing (Back would otherwise leave the screen).
hide_keyboard() {
  if adb shell dumpsys input_method | grep -q "mInputShown=true"; then
    adb shell input keyevent KEYCODE_BACK
    sleep 1
  fi
}

PKG=app.remap.maps

# Opens a link in ReMap and gives the map time to draw.
open_link() {
  adb shell am start -W -a android.intent.action.VIEW -d "'$1'" -p "$PKG" > /dev/null
  sleep 10
}

# Lists the words on screen in the log, to see where a step went wrong.
words() {
  adb shell uiautomator dump "$DUMP" > /dev/null 2>&1
  echo "On screen: $(adb exec-out cat "$DUMP" | grep -oE '(text|content-desc)="[^"]+"' | sort -u | tr '\n' ' ' | cut -c1-900)"
}

# A slow emulator can report its own System UI as not responding; keep that off the pictures.
adb shell settings put global hide_error_dialogs 1
adb install "$APK" || { echo "::error::Couldn't install the APK."; exit 1; }
# Gesture navigation, as on a phone set up today.
adb shell cmd overlay enable-exclusive --category com.android.internal.systemui.navbar.gestural
grant_all "$PKG"
# Lets ReMap open the map sites' links, as Settings > Open map links in the app does.
adb shell pm set-app-links-user-selection --user 0 --package "$PKG" true all
adb shell monkey -p "$PKG" -c android.intent.category.LAUNCHER 1 > /dev/null 2>&1
sleep 10
# The emulator's own home screen sometimes freezes while starting; its dialog would cover the app.
for _ in 1 2 3; do find_node Wait > /dev/null || break; tap Wait; sleep 8; done
words

# Waits up to about two minutes for something to show.
wait_for() {
  local i
  for i in $(seq 1 25); do find_node "$@" > /dev/null && return 0; done
  echo "::warning title=Screenshots::Gave up waiting for \"$*\"."
  return 1
}

# First start: the world overview map, then on to the map itself.
tap Download && sleep 5
wait_for matching "^(go to map|menu|search)$"
words
tap matching "^go to map$" && sleep 8
words

# Monaco's map. Its button may say how big it is; on Wi-Fi it can also start by itself.
CASINO='https://www.google.com/maps/place/Casino+de+Monte-Carlo/@43.7392,7.4276,17z/data=!4m2!3d43.7391!4d7.4278'
open_link "$CASINO"
words
tap matching "^download( map)?( ?\\(.*)?$" && sleep 40
sleep 20
words
open_link "$CASINO"
words
shot google-link
open_link 'https://maps.apple.com/?ll=43.7309,7.4254&q=Oceanographic+Museum&z=16'
shot apple-link
open_link 'https://www.google.com/maps/search/restaurant/@43.7347,7.4206,16z'
words
shot search-link
adb shell input keyevent KEYCODE_BACK; sleep 3
words

open_link 'https://www.google.com/maps?q=43.7384,7.4246'
shot google-point
open_link 'geo:43.7347,7.4206?z=15'
adb shell input keyevent KEYCODE_BACK; sleep 2
if tap matching "^(menu|more)$"; then
  sleep 2; words
  tap Settings && sleep 3 && words && shot settings
fi

ls -la "$OUT"/*.png
