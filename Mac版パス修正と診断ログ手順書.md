# Interstellar Console Mac版 パス修正と診断ログ手順書

- 対象: GitHub リポジトリ ehjivh/misato_stellarium_mac（2026-11-20 に現行内容を確認）
- 方針: Mac専用フォークは作らない。修正は macos/ と mk_pkg.sh の範囲に収め、Windows版の上書きコピーで追従できる形を保つ。本書は手順書であり、リポジトリへの反映は行っていない。

## 修正1: macos/setup_mac.command — パッケージルートの解決

### 現在の内容

冒頭:

```bash
cd "$(dirname "$0")" || exit 1
PKG_ROOT="$(pwd)"
```

続く判定:

```bash
[ -d "$PKG_ROOT/interstellar-console" ] || fail "interstellar-console directory not found. Run this from the package root."
```

### 問題

スクリプトのあるフォルダを無条件にパッケージルートとするため、リポジトリの macos/ から実行すると macos/interstellar-console を探して即終了する。リポジトリではパッケージの中身（interstellar-console/、art/、VERSION.txt）は隣の interstellar-console-windows/ にある。

### 正しい内容

冒頭を次のように置き換える。

```bash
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
```

### ランチャー生成の修正

あわせて末尾のランチャー生成も、スクリプトと同じフォルダを優先する形に直す。

現在:

```bash
bash "$PKG_ROOT/make_launchers.sh" "$HOME/Desktop" "$SRC/src"
```

修正後:

```bash
LAUNCHER="$SCRIPT_DIR/make_launchers.sh"
[ -f "$LAUNCHER" ] || LAUNCHER="$PKG_ROOT/make_launchers.sh"
bash "$LAUNCHER" "$HOME/Desktop" "$SRC/src"
```

## 修正2: interstellar-console-windows/interstellar-console/src/mk_pkg.sh — MACOS_DIR の既定値

### 現在の内容

macOS フルパッケージ作成の節:

```bash
MACOS_DIR=${MACOS_DIR:-`dirname $0`/macos}
```

### 問題

README の実行方法（interstellar-console-windows/ で `./interstellar-console/src/mk_pkg.sh <ソースディレクトリ名> <バージョン>`）では dirname $0 が interstellar-console/src となり、既定値は実在しない interstellar-console/src/macos を指す。直後の `[ -d $MACOS_DIR ]` で静かにスキップされ、macOS フルパッケージの ZIP に setup_mac.command と make_launchers.sh が入らない。

### 正しい内容

```bash
MACOS_DIR=${MACOS_DIR:-`dirname $0`/../../../macos}
```

src/ から3つ上がリポジトリルートで、その下の macos/ が実在の場所である。環境変数 MACOS_DIR による上書きは従来どおり使える。

## 診断ログの取得手順（Mac で実行）

ログの内容そのものは Mac での実行待ちであり、ここでは取得手順と送付形式のみを示す。Muse が Mac へ直接アクセスすることはしない。

### 1. 環境情報を取る

ターミナルで実行し、出力を1つのテキストファイルに保存する。

```bash
{ sw_vers; uname -m; which -a tclsh wish; echo 'puts [info patchlevel]' | tclsh; /usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' /Applications/Stellarium.app/Contents/Info.plist; } > ~/Desktop/isc_env.txt 2>&1
```

### 2. セットアップの実行ログを取る

リポジトリの macos/ で実行する（ダイアログが出たら通常どおり答える）。

```bash
cd <リポジトリ>/macos
bash -x ./setup_mac.command ja 2>&1 | tee ~/Desktop/isc_setup_log.txt
```

### 3. コピー結果を確認する

```bash
ls ~/Library/Application\ Support/Stellarium/scripts/interstellar-console | head -50
```

### 4. 起動の実行ログを取る

```bash
cd ~/Library/Application\ Support/Stellarium/scripts/interstellar-console
tclsh exec_isc.tcl -navi 2>&1 | tee ~/Desktop/isc_run_log.txt
```

エラーが出た場合は、表示された Tcl のエラーメッセージ全文（スタックトレースを含む）がログに残る。

### 5. Stellarium 本体のログを確認する

- 起動した場合: `~/Library/Application Support/Stellarium/log.txt`
- アプリが異常終了した場合: `~/Library/Logs/DiagnosticReports/` にある該当日時・該当アプリの .ips ファイルも対象になる。

## 送り返す形

- isc_env.txt、isc_setup_log.txt、isc_run_log.txt の3ファイルをそのまま送る（要約せず全文）。
- Stellarium が起動した場合は log.txt、異常終了した場合は該当する .ips も添える。
- あわせて「どの手順のどの段階で止まったか」「画面に出たダイアログの文言」を一言添える。
