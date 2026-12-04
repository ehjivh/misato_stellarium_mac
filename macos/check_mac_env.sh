#!/bin/bash
# =====================================================================
# INTERSTELLAR CONSOLE for macOS - Environment Check
#
# 「Mac対応の要点とWindowsとの差分.md」に記載した Mac 動作の要件が、
# このマシンの環境で満たされているかを機械的に確認する。
#
# Usage:
#   bash macos/check_mac_env.sh [--live | --static]
#
#   (no option)  静的確認を行い、Stellarium が起動中なら実動確認も行う
#   --live       実動確認まで必ず行う（Stellarium 未起動なら FAIL）
#   --static     静的確認のみ行う
#
# Exit code: 0 = FAIL なし, 1 = FAIL あり
# =====================================================================

MODE="auto"
case "${1:-}" in
  --live)   MODE="live" ;;
  --static) MODE="static" ;;
  "")       MODE="auto" ;;
  *) echo "unknown option: $1" >&2; exit 2 ;;
esac

PASS_N=0; FAIL_N=0; SKIP_N=0
pass() { PASS_N=$((PASS_N+1)); echo "[PASS] $1"; }
fail() { FAIL_N=$((FAIL_N+1)); echo "[FAIL] $1"; }
skip() { SKIP_N=$((SKIP_N+1)); echo "[SKIP] $1"; }
info() { echo "  .... $1"; }

USER_DIR="$HOME/Library/Application Support/Stellarium"
DEST="$USER_DIR/scripts/interstellar-console"
STEL_APP="/Applications/Stellarium.app"
STEL_RES="$STEL_APP/Contents/Resources"
API="http://localhost:8090"

echo "== Interstellar Console / macOS environment check =="
echo "mode: $MODE"
echo

# ---------------------------------------------------------------------
echo "-- A. 基盤（OS / Stellarium / Tcl-Tk） --"

if [ "$(uname -s)" = "Darwin" ]; then
  pass "OS は macOS (Darwin)、アーキテクチャ: $(uname -m)"
else
  fail "OS が Darwin ではない: $(uname -s)。このスクリプトは Mac 専用である"
fi

STEL_VER=""
if [ -d "$STEL_APP" ]; then
  if [ -x /usr/libexec/PlistBuddy ]; then
    STEL_VER=$(/usr/libexec/PlistBuddy -c "Print :CFBundleShortVersionString" "$STEL_APP/Contents/Info.plist" 2>/dev/null)
  fi
  if [ -n "$STEL_VER" ]; then
    case "$STEL_VER" in
      24.*) pass "Stellarium $STEL_VER（24.4 系として扱われる）" ;;
      25.*) pass "Stellarium $STEL_VER（25.4 系として扱われる）" ;;
      *)    pass "Stellarium $STEL_VER（想定は 24.x / 25.x）" ;;
    esac
  else
    fail "Stellarium.app はあるがバージョンを取得できない"
  fi
else
  fail "$STEL_APP が存在しない"
fi

# Tcl/Tk: 8.6 以上が「ランチャーから見える形」で存在するか
patchlevel_of() { echo 'puts $tcl_patchLevel' | "$1" 2>/dev/null; }
ge_86() { # $1 = "8.6.17" -> 0 if >= 8.6
  local maj min
  maj=$(echo "$1" | cut -d. -f1); min=$(echo "$1" | cut -d. -f2)
  [ "$maj" -gt 8 ] 2>/dev/null && return 0
  [ "$maj" -eq 8 ] 2>/dev/null && [ "$min" -ge 6 ] 2>/dev/null && return 0
  return 1
}
BEST_TCLSH=""; BEST_VER=""
for d in "$(dirname "$(command -v tclsh 2>/dev/null)" 2>/dev/null)" \
         /opt/homebrew/opt/tcl-tk@8/bin /opt/homebrew/opt/tcl-tk/bin \
         /opt/homebrew/bin /usr/local/bin /usr/bin; do
  [ -n "$d" ] && [ -x "$d/tclsh" ] || continue
  v=$(patchlevel_of "$d/tclsh")
  info "tclsh 候補: $d/tclsh -> ${v:-取得不可}"
  if [ -n "$v" ] && ge_86 "$v"; then BEST_TCLSH="$d/tclsh"; BEST_VER="$v"; break; fi
done
if [ -n "$BEST_TCLSH" ]; then
  pass "Tcl/Tk $BEST_VER が利用可能: $BEST_TCLSH"
  if [ -x "$(dirname "$BEST_TCLSH")/wish" ]; then
    pass "wish が同じ場所にある: $(dirname "$BEST_TCLSH")/wish"
  else
    fail "wish が $BEST_TCLSH と同じ場所にない（GUI が起動できない）"
  fi
else
  fail "Tcl/Tk 8.6 以上が見つからない。brew install tcl-tk@8 が必要（標準の /usr/bin は 8.5）"
fi
echo

# ---------------------------------------------------------------------
echo "-- B. インストール状態（setup の成果物） --"

if [ -d "$DEST" ]; then
  pass "配置先が存在する: $DEST"
else
  fail "配置先が存在しない: $DEST（setup_mac.command を実行すること）"
fi

REQ_FILES="exec_isc.tcl misato-gui.tcl iscserv.tcl isc-prepare.tcl isc-scheduler.tcl system-proc.tcl localConfig.ssc getCurrentMinFps.ssc"
MISSING=""
for f in $REQ_FILES; do [ -f "$DEST/$f" ] || MISSING="$MISSING $f"; done
if [ -z "$MISSING" ]; then
  pass "必須ファイルが揃っている（$(echo $REQ_FILES | wc -w | tr -d ' ') 件）"
else
  fail "必須ファイルが不足している:$MISSING"
fi

# .inc 6件が「代入形式」になっているか（commit 92fc87a の回帰確認）
INC_NAMES="getFlagDomeMode getFlagSaveAppLanguage setFlagSaveAppLanguage getFlagSkyImage moveZoomToSelected getStellariumVersionNumber"
INC_OK=0; INC_BAD=""
for n in $INC_NAMES; do
  if [ -f "$DEST/$n.inc" ] && grep -q "^$n = function" "$DEST/$n.inc"; then
    INC_OK=$((INC_OK+1))
  else
    INC_BAD="$INC_BAD $n"
  fi
done
if [ -z "$INC_BAD" ]; then
  pass ".inc 6件すべてが代入形式である（Stellarium 25.4 のエンジンで定義が残る）"
else
  fail ".inc が代入形式でない、または存在しない:$INC_BAD（旧形式では ReferenceError になる）"
fi

# tcl-path.txt: ランチャーが Tcl/Tk 8.6+ を見つけるための記録
TP="$DEST/tcl-path.txt"
if [ -f "$TP" ]; then
  TDIR=""
  while IFS= read -r line; do [ -n "$line" ] && { TDIR="$line"; break; }; done < "$TP"
  if [ -n "$TDIR" ] && [ -x "$TDIR/tclsh" ]; then
    tv=$(patchlevel_of "$TDIR/tclsh")
    if [ -n "$tv" ] && ge_86 "$tv"; then
      pass "tcl-path.txt が Tcl/Tk $tv を指している: $TDIR"
    else
      fail "tcl-path.txt の指す tclsh が 8.6 未満である: $TDIR -> ${tv:-取得不可}"
    fi
  else
    fail "tcl-path.txt はあるが、有効な tclsh を指していない: ${TDIR:-（空）}"
  fi
else
  fail "tcl-path.txt がない（Finder 起動時に Tcl/Tk 8.5 を掴む恐れがある）。setup を再実行すること"
fi

L_MISSING=""
for app in "ISC Navigator.app" "ISC Dome.app" "ISC GUI (Rescue).app" "ISC Remote.app"; do
  [ -x "$HOME/Desktop/$app/Contents/MacOS/launcher" ] || L_MISSING="$L_MISSING $app"
done
if [ -z "$L_MISSING" ]; then
  pass "Desktop ランチャー4件が生成され、実行可能である"
else
  fail "ランチャーが不足、または実行権限がない:$L_MISSING"
fi

if [ -f "$USER_DIR/skycultures/japanese_misato-art/index.json" ]; then
  pass "星座絵 japanese_misato-art が配置されている"
else
  fail "星座絵 japanese_misato-art が配置されていない"
fi

if [ -f "$STEL_RES/translations/stellarium-skycultures/ja.qm" ]; then
  pass "ja.qm が Stellarium 本体へ配置されている"
else
  fail "ja.qm が Stellarium 本体へ配置されていない（setup 時の書き込み権限を確認）"
fi

CFG="$USER_DIR/config.ini"
if [ -f "$CFG" ]; then
  if grep -q "^\[RemoteControl\]" "$CFG" && \
     awk '/^\[RemoteControl\]/{f=1;next} /^\[/{f=0} f && /autostart[[:space:]]*=[[:space:]]*true/{found=1} END{exit !found}' "$CFG"; then
    pass "config.ini に RemoteControl の autostart = true がある"
  else
    fail "config.ini に RemoteControl の autostart = true がない（isc-prepare が未実行か未反映）"
  fi
else
  fail "config.ini が存在しない: $CFG"
fi
echo

# ---------------------------------------------------------------------
echo "-- C. 実動確認（Stellarium 起動中に RemoteControl 経由で検証） --"

API_UP=0
if curl -s -m 3 "$API/api/main/status" > /dev/null 2>&1; then API_UP=1; fi

RUN_LIVE=0
case "$MODE" in
  live)   RUN_LIVE=1 ;;
  static) RUN_LIVE=0 ;;
  auto)   [ "$API_UP" = 1 ] && RUN_LIVE=1 ;;
esac

if [ "$RUN_LIVE" = 0 ]; then
  skip "実動確認は行わない（Stellarium 未起動、または --static 指定）"
elif [ "$API_UP" = 0 ]; then
  fail "RemoteControl (8090) が応答しない。Stellarium を起動し、プラグイン有効化を確認すること"
else
  pass "RemoteControl が応答する: $API/api/main/status"

  # C2: .inc の関数がエンジン上で定義として残るか（今回の不具合の確定テスト）
  TEST_SSC="$DEST/check_engine.ssc"
  OUT_F="$USER_DIR/_tmp_check_engine.isc.txt"
  rm -f "$OUT_F"
  cat > "$TEST_SSC" << 'SSC_EOF'
include("./getFlagDomeMode.inc");
core.resetOutput();
core.output("typeof=" + typeof getFlagDomeMode);
try { core.output("call=" + getFlagDomeMode()); } catch (e) { core.output("call=ERROR:" + e); }
core.saveOutputAs("_tmp_check_engine.isc.txt");
SSC_EOF
  curl -s -m 5 -X POST -d 'id=interstellar-console/check_engine.ssc' "$API/api/scripts/run" > /dev/null 2>&1
  sleep 2
  if [ -f "$OUT_F" ] && grep -q "typeof=function" "$OUT_F"; then
    pass "エンジン上で getFlagDomeMode が function として定義される（$(grep -o 'call=[^ ]*' "$OUT_F" | head -1)）"
  else
    fail "エンジン上で getFlagDomeMode が定義されない（typeof=undefined）。 .inc の形式を確認すること"
  fi
  rm -f "$TEST_SSC" "$OUT_F"

  # C3: getCurrentMinFps.ssc の一気通貫（結果ファイルに SafeInitFactor が書かれるか）
  FPS_F="$USER_DIR/_tmp_currentMinFps.isc.txt"
  BEFORE=0; [ -f "$FPS_F" ] && BEFORE=$(stat -f %m "$FPS_F" 2>/dev/null || echo 0)
  curl -s -m 5 -X POST -d 'id=interstellar-console/getCurrentMinFps.ssc' "$API/api/scripts/run" > /dev/null 2>&1
  sleep 2
  AFTER=0; [ -f "$FPS_F" ] && AFTER=$(stat -f %m "$FPS_F" 2>/dev/null || echo 0)
  if [ "$AFTER" -gt "$BEFORE" ] && grep -q "SafeInitFactor," "$FPS_F"; then
    pass "getCurrentMinFps.ssc が完走し、SafeInitFactor を含む結果が生成された"
  else
    fail "getCurrentMinFps.ssc の結果が更新されない、または SafeInitFactor がない（GUI 起動時エラーの再発条件）"
  fi

  # C4: ISC サーバ (8091) は情報表示のみ（ISC 起動中のみ立つ）
  if (exec 3<>"/dev/tcp/127.0.0.1/8091") 2>/dev/null; then
    info "ISC サーバ (8091) のポートは開いている（ISC 起動中）"
    exec 3>&- 3<&-
  else
    info "ISC サーバ (8091) は未起動（Stellarium 単体起動では正常）"
  fi
fi
echo

# ---------------------------------------------------------------------
echo "== 結果: PASS $PASS_N / FAIL $FAIL_N / SKIP $SKIP_N =="
[ "$FAIL_N" = 0 ] && exit 0 || exit 1
