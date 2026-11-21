#!/bin/bash
#
# INTERSTELLAR CONSOLE for macOS
# Generates the launcher applications (.app).
#
# Usage: make_launchers.sh <output_dir> [icon_dir]
#   output_dir : directory where the .app bundles are created (e.g. ~/Desktop)
#   icon_dir   : directory containing icon48_*.ico (optional)
#

OUT_DIR="$1"
ICON_DIR="$2"

if [ -z "$OUT_DIR" ]; then
  echo "[USAGE] $0 output_dir [icon_dir]"
  exit 1
fi
mkdir -p "$OUT_DIR" || exit 1

# name | command line | icon file | bundle id suffix
make_app() {
  local NAME="$1" CMD="$2" ICON="$3" ID="$4"
  local APP="$OUT_DIR/$NAME.app"

  rm -rf "$APP"
  mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"

  cat > "$APP/Contents/MacOS/launcher" <<EOF
#!/bin/bash
# Finder does not pass /opt/homebrew/bin through PATH.
export PATH="/opt/homebrew/bin:/opt/homebrew/opt/tcl-tk@8/bin:/opt/homebrew/opt/tcl-tk/bin:/usr/local/bin:\$PATH"

ISC_DIR="\$HOME/Library/Application Support/Stellarium/scripts/interstellar-console"
if [ -f "\$ISC_DIR/tcl-path.txt" ]; then
  while IFS= read -r line || [ -n "\$line" ]; do
    line="\${line%\$'\r'}"
    case "\$line" in
      ""|"#"*) ;;
      *) export PATH="\$line:\$PATH" ;;
    esac
  done < "\$ISC_DIR/tcl-path.txt"
fi

if [ ! -d "\$ISC_DIR" ]; then
  osascript -e 'display dialog "Interstellar Console is not installed. Please run setup_mac.command first." buttons {"OK"} with icon stop'
  exit 1
fi
cd "\$ISC_DIR" || exit 1

$CMD
EOF
  chmod +x "$APP/Contents/MacOS/launcher"

  local ICON_KEY=""
  if [ -n "$ICON" ] && [ -f "$ICON_DIR/$ICON" ]; then
    make_icns "$ICON_DIR/$ICON" "$APP/Contents/Resources/AppIcon.icns" && ICON_KEY="AppIcon"
  fi

  cat > "$APP/Contents/Info.plist" <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>CFBundleName</key><string>$NAME</string>
  <key>CFBundleDisplayName</key><string>$NAME</string>
  <key>CFBundleIdentifier</key><string>jp.misato-observatory.isc.$ID</string>
  <key>CFBundleExecutable</key><string>launcher</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>CFBundleVersion</key><string>1.0</string>
  <key>CFBundleIconFile</key><string>$ICON_KEY</string>
  <key>LSUIElement</key><true/>
</dict>
</plist>
EOF
  echo "created: $APP"
}

# .ico -> .icns using sips / iconutil
make_icns() {
  local SRC="$1" DST="$2"
  command -v sips >/dev/null 2>&1 || return 1
  command -v iconutil >/dev/null 2>&1 || return 1
  local TMP
  TMP="$(mktemp -d)"
  local SET="$TMP/AppIcon.iconset"
  mkdir -p "$SET"
  sips -s format png "$SRC" --out "$TMP/base.png" >/dev/null 2>&1 || { rm -rf "$TMP"; return 1; }
  for s in 16 32 128 256 512; do
    sips -z $s $s "$TMP/base.png" --out "$SET/icon_${s}x${s}.png" >/dev/null 2>&1
    sips -z $((s*2)) $((s*2)) "$TMP/base.png" --out "$SET/icon_${s}x${s}@2x.png" >/dev/null 2>&1
  done
  iconutil -c icns "$SET" -o "$DST" >/dev/null 2>&1
  local RET=$?
  rm -rf "$TMP"
  return $RET
}

make_app "ISC Navigator"       'exec tclsh -encoding utf-8 exec_isc.tcl -navi'                  icon48_s.ico navigator
make_app "ISC Dome"            'exec tclsh -encoding utf-8 exec_isc.tcl -dome'                  icon48_b.ico dome
make_app "ISC GUI (Rescue)"    'exec tclsh -encoding utf-8 exec_isc.tcl -rescue -gui-only'      icon48_p.ico gui
make_app "ISC Remote"          'exec wish -encoding utf-8 misato-gui.tcl'                       icon48_g.ico remote

