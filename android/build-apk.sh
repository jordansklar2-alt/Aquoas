#!/usr/bin/env bash
# Build Aqua Phone 10 (Windows Phone style live-tile APK) without Gradle.
#
# Requires: JDK 11+ (javac/keytool), Android build-tools (aapt2, d8,
# zipalign, apksigner), an Android platform android.jar, zip, python3.
#
# Usage:
#   ANDROID_BUILD_TOOLS=$HOME/Sdk/build-tools/35.0.0 \
#   ANDROID_PLATFORM=$HOME/Sdk/platforms/android-35/android.jar \
#   ./build-apk.sh
#
# Output: dist/AquaPhone10-debug.apk  (debug-signed, ready to sideload)
set -euo pipefail
cd "$(dirname "$0")"

: "${ANDROID_BUILD_TOOLS:?set ANDROID_BUILD_TOOLS to a build-tools dir (contains aapt2/d8/apksigner/zipalign)}"
: "${ANDROID_PLATFORM:?set ANDROID_PLATFORM to the platform android.jar}"

AAPT2="$ANDROID_BUILD_TOOLS/aapt2"
D8="$ANDROID_BUILD_TOOLS/d8"
ZIPALIGN="$ANDROID_BUILD_TOOLS/zipalign"
APKSIGNER="$ANDROID_BUILD_TOOLS/apksigner"

OUT_DIR="../dist"
NAME="AquaPhone10"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
KEYSTORE="${AQUA_KEYSTORE:-$HOME/.aquaos/debug.keystore}"

echo "==> [1/6] aapt2 compile resources"
"$AAPT2" compile --dir res -o "$WORK/res.zip"

echo "==> [2/6] aapt2 link (manifest + assets)"
"$AAPT2" link -o "$WORK/base.apk" \
  -I "$ANDROID_PLATFORM" \
  --manifest AndroidManifest.xml \
  -A assets \
  --java "$WORK/gen" \
  --min-sdk-version 21 \
  --target-sdk-version 34 \
  --version-code 1 \
  --version-name 0.1.0 \
  --auto-add-overlay \
  "$WORK/res.zip"

echo "==> [3/6] javac"
mkdir -p "$WORK/classes"
find java "$WORK/gen" -name '*.java' > "$WORK/sources.txt"
javac -source 11 -target 11 \
  -classpath "$ANDROID_PLATFORM" \
  -d "$WORK/classes" \
  -encoding UTF-8 \
  -nowarn \
  @"$WORK/sources.txt"

echo "==> [4/6] d8 dex"
find "$WORK/classes" -name '*.class' > "$WORK/classes.txt"
"$D8" --release --lib "$ANDROID_PLATFORM" --min-api 21 \
  --output "$WORK" @"$WORK/classes.txt" 2>/dev/null
(cd "$WORK" && zip -q base.apk classes.dex)

echo "==> [5/6] zipalign"
"$ZIPALIGN" -f 4 "$WORK/base.apk" "$WORK/aligned.apk"

echo "==> [6/6] apksigner"
if [ ! -f "$KEYSTORE" ]; then
  mkdir -p "$(dirname "$KEYSTORE")"
  keytool -genkeypair -v \
    -keystore "$KEYSTORE" -storepass aquaos -keypass aquaos \
    -alias aquaphone -keyalg RSA -keysize 2048 -validity 10000 \
    -dname "CN=Aqua Phone 10, OU=AquaOS, O=Aquoas, C=US" >/dev/null 2>&1
  echo "    generated fresh debug keystore: $KEYSTORE"
fi
mkdir -p "$OUT_DIR"
"$APKSIGNER" sign \
  --ks "$KEYSTORE" --ks-pass pass:aquaos --key-pass pass:aquaos \
  --ks-key-alias aquaphone \
  --out "$OUT_DIR/$NAME-debug.apk" \
  "$WORK/aligned.apk"

"$APKSIGNER" verify --print-certs "$OUT_DIR/$NAME-debug.apk" | head -4
echo "==> OK: $OUT_DIR/$NAME-debug.apk ($(du -h "$OUT_DIR/$NAME-debug.apk" | cut -f1))"
