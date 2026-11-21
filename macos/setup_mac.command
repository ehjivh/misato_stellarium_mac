#!/bin/bash
#
# INTERSTELLAR CONSOLE for macOS  Installer
# Copyright (C) 2025- Misato Observatory, Wakayama, Japan
#
# Run this from the package root (the directory that contains
# "interstellar-console/", "art/" and VERSION.txt).
#

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
if [ -d "$SCRIPT_DIR/interstellar-console" ]; then
  # 配布パッケージ内: setup_mac.command がパッケージルートにある
  PKG_ROOT="$SCRIPT_DIR"
elif [ -d "$SCRIPT_DIR/../interstellar-console-windows/interstellar-console" ]; then
  # リポジトリ内: macos/ から実行した場合
  PKG_ROOT="$(cd "$SCRIPT_DIR/../interstellar-console-windows" && pwd)"
else
  echo "ERROR: interstellar-console directory not found. Run this from the package root."
  exit 1
fi
cd "$PKG_ROOT" || exit 1

STEL_APP="/Applications/Stellarium.app"
STEL_RES="$STEL_APP/Contents/Resources"
USER_DIR="$HOME/Library/Application Support/Stellarium"
SSC_DIR="$USER_DIR/scripts"
DEST_DIR="$SSC_DIR/interstellar-console"
SKY_DIR="$USER_DIR/skycultures"
LAND_DIR="$USER_DIR/landscapes"
TEX_DIR="$USER_DIR/textures"
QM_DIR="$STEL_RES/translations/stellarium-skycultures"

# language
case "${LANG:-}" in
  ja*) LANGSEL=ja ;;
  *)   LANGSEL=en ;;
esac
if [ -n "$1" ]; then LANGSEL="$1"; fi

msg() {   # msg "text" [icon: note|caution|stop]
  osascript -e "display dialog \"$1\" buttons {\"OK\"} default button 1 with icon ${2:-note}" >/dev/null 2>&1
}
fail() {
  echo "ERROR: $1"
  msg "$1" stop
  exit 1
}

echo "//"
echo "// INTERSTELLAR CONSOLE  Installer (macOS)"
echo "//"

############################################################
# 1. Environment check
############################################################

[ -d "$STEL_APP" ] || fail "Stellarium is not installed in /Applications."
[ -d "$PKG_ROOT/interstellar-console" ] || fail "interstellar-console directory not found. Run this from the package root."

STEL_VER="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$STEL_APP/Contents/Info.plist" 2>/dev/null)"
echo "Stellarium version: $STEL_VER"
case "$STEL_VER" in
  24.*) VER_DIR="24.4"; MW_ORIG="milkyway.orig-v24.4.png" ;;
  *)    VER_DIR="25.4"; MW_ORIG="milkyway.orig-v25.4.png" ;;
esac

export PATH="/opt/homebrew/bin:/opt/homebrew/opt/tcl-tk@8/bin:/opt/homebrew/opt/tcl-tk/bin:/usr/local/bin:$PATH"
for c in wish tclsh curl; do
  command -v $c >/dev/null 2>&1 || fail "'$c' was not found. Please run: brew install tcl-tk"
done
TCLV="$(echo 'puts [info patchlevel]' | tclsh 2>/dev/null)"
echo "Tcl version: $TCLV"
case "$TCLV" in
  8.[0-5]*|"") fail "Tcl/Tk 8.6 or later is required (found: ${TCLV:-none}). Please run: brew install tcl-tk" ;;
esac

SRC="$PKG_ROOT/interstellar-console"
ART="$PKG_ROOT/art"

############################################################
# 2. Copy files
############################################################

echo "DESTDIR: $DEST_DIR"
mkdir -p "$DEST_DIR/images" "$DEST_DIR/media" "$DEST_DIR/examples" "$DEST_DIR/milkyway" \
         "$LAND_DIR" "$TEX_DIR" "$SKY_DIR" || fail "Failed to create directories."

cp -f "$PKG_ROOT/VERSION.txt" "$DEST_DIR/" 2>/dev/null
for pat in '*.tcl' 'splash*.gif' '*.inc' '*.ssc' '*.sh' '*.txt'; do
  for f in "$SRC"/$pat; do [ -e "$f" ] && cp -f "$f" "$DEST_DIR/"; done
done
cp -f "$SRC"/images/* "$DEST_DIR/images/" 2>/dev/null
cp -Rf "$SRC"/media/.     "$DEST_DIR/media/"     2>/dev/null
cp -Rf "$SRC"/examples/.  "$DEST_DIR/examples/"  2>/dev/null
cp -Rf "$SRC"/milkyway/.  "$DEST_DIR/milkyway/"  2>/dev/null
cp -Rf "$SRC"/landscapes/. "$LAND_DIR/"          2>/dev/null
chmod +x "$DEST_DIR"/*.sh 2>/dev/null

# local init location
if [ "$LANGSEL" = "ja" ]; then
  cp -f "$DEST_DIR/localInitLocation.ja_JP.ssc" "$DEST_DIR/localInitLocation.ssc" 2>/dev/null
  echo ja > "$DEST_DIR/isc-lang.txt"
else
  cp -f "$DEST_DIR/localInitLocation.en_US.ssc" "$DEST_DIR/localInitLocation.ssc" 2>/dev/null
  echo en > "$DEST_DIR/isc-lang.txt"
fi

# Japanese translation of sky cultures (inside the .app bundle, with backup)
if [ -f "$SRC/$VER_DIR/translations/ja.qm" ]; then
  if [ -w "$QM_DIR" ] || [ -w "$STEL_APP" ]; then
    if [ -f "$QM_DIR/ja.qm" ] && [ ! -f "$QM_DIR/ja.qm.old" ]; then
      mv "$QM_DIR/ja.qm" "$QM_DIR/ja.qm.old"
    fi
    cp -f "$SRC/$VER_DIR/translations/ja.qm" "$QM_DIR/ja.qm"
  else
    echo "WARNING: cannot write to $QM_DIR (try running with sudo)."
  fi
fi

# Sky cultures
MODERN_ILL="$STEL_RES/skycultures/modern/illustrations"
for sc in japanese_default-art english_default-art japanese_misato-art english_misato-art; do
  mkdir -p "$SKY_DIR/$sc/illustrations"
done
D="$SRC/$VER_DIR"
cp -f "$D/japanese_default-art/japanese_default-art.json" "$SKY_DIR/japanese_default-art/index.json"
cp -f "$D/japanese_default-art/description.md"            "$SKY_DIR/japanese_default-art/description.md"
cp -f "$D/english_default-art/english_default-art.json"   "$SKY_DIR/english_default-art/index.json"
cp -f "$D/english_default-art/description.md"             "$SKY_DIR/english_default-art/description.md"
cp -f "$D/japanese_default-art/japanese_misato-art.json"  "$SKY_DIR/japanese_misato-art/index.json"
cp -f "$D/english_default-art/english_misato-art.json"    "$SKY_DIR/english_misato-art/index.json"
if [ -d "$MODERN_ILL" ]; then
  cp -f "$MODERN_ILL"/* "$SKY_DIR/japanese_default-art/illustrations/"
  cp -f "$MODERN_ILL"/* "$SKY_DIR/english_default-art/illustrations/"
fi
if [ -d "$ART" ]; then
  cp -f "$ART/description.ja.md" "$SKY_DIR/japanese_misato-art/description.md"
  cp -f "$ART/description.en.md" "$SKY_DIR/english_misato-art/description.md"
  cp -f "$ART"/*.png "$SKY_DIR/japanese_misato-art/illustrations/"
  cp -f "$ART"/*.png "$SKY_DIR/english_misato-art/illustrations/"
  cp -f "$SKY_DIR/english_misato-art/illustrations/aquila.rotated.png" \
        "$SKY_DIR/english_misato-art/illustrations/aquila.png" 2>/dev/null
fi

# Milky Way texture
if [ "$LANGSEL" = "ja" ]; then
  Q="全天スクリーンへの投影やプレゼンテーション用に最適化された高品質な天の川テクスチャをインストールしますか？(特別な理由がなければ「はい」を選択)"
  YES="はい"; NO="いいえ"
else
  Q="Install the high-quality Milky Way texture optimized for full-dome projection or presentations? (Select Yes unless you have a specific reason.)"
  YES="Yes"; NO="No"
fi
ANS="$(osascript -e "button returned of (display dialog \"$Q\" buttons {\"$NO\", \"$YES\"} default button \"$YES\" with title \"Setup: Interstellar Console\")" 2>/dev/null)"
if [ "$ANS" = "$NO" ]; then
  cp -f "$DEST_DIR/milkyway/$MW_ORIG" "$TEX_DIR/milkyway.png"
else
  cp -f "$DEST_DIR/milkyway/milkyway.0.90.png" "$TEX_DIR/milkyway.png"
fi

# Avoid Gatekeeper / signature trouble after touching the bundle
xattr -cr "$STEL_APP" 2>/dev/null

# Record where tclsh was found, so the Finder-launched .app bundles
# (whose PATH lacks Homebrew's keg-only directories) can find Tcl/Tk 8.6+.
TCLSH_BIN="$(command -v tclsh || true)"
if [ -n "$TCLSH_BIN" ]; then
  dirname "$TCLSH_BIN" > "$DEST_DIR/tcl-path.txt"
  echo "Tcl/Tk path recorded in tcl-path.txt: $(dirname "$TCLSH_BIN")"
fi

############################################################
# 3. Launchers on the Desktop
############################################################

LAUNCHER="$SCRIPT_DIR/make_launchers.sh"
[ -f "$LAUNCHER" ] || LAUNCHER="$PKG_ROOT/make_launchers.sh"
bash "$LAUNCHER" "$HOME/Desktop" "$SRC/src"

if [ "$LANGSEL" = "ja" ]; then
  msg "セットアップ完了！"
else
  msg "Setup complete!"
fi
echo "Setup complete!"

