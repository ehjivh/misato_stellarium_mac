# Interstellar Console の Mac 対応 ― 要点と Windows との差分

Interstellar Console（ISC）を macOS で動作させるために必要だった対応を、Windows 版との差分として整理する。
対象バージョンは ISC 1.4f、Stellarium 25.4 である。

## 動作確認環境（2026-11-21）

| 項目 | 値 |
|---|---|
| ハードウェア | MacBook Air（M1、Apple Silicon） |
| OS | macOS 27.0.1 |
| Stellarium | 25.4.0（`/Applications/Stellarium.app`） |
| Tcl/Tk | 8.6.17（Homebrew `tcl-tk@8`） |
| 確認内容 | setup の完走、Desktop ランチャーの生成、`exec_isc.tcl -navi` による起動と GUI 初期化の完走 |

## 1. 前提 ― 共有コアと OS 依存部分の分離

ISC の本体は Tcl/Tk 製の GUI（`misato-gui.tcl` ほか）と、Stellarium 内蔵スクリプト（`.ssc` / `.inc`）であり、GUI と Stellarium は HTTP（RemoteControl プラグイン、ポート 8090）と ISC サーバ（ポート 8091）で連携する。この本体は Windows / Mac で共有し、Mac 専用フォークは作らない。

OS に依存する処理は次の場所に閉じ込める設計とした。

- `system-proc.tcl`：プロセス操作・パス解決などの OS 依存処理を集約し、`get_os_name`（`uname` による Darwin 判定）で分岐する
- `macos/`：インストーラ（`setup_mac.command`）とランチャー生成（`make_launchers.sh`）
- `local-config.tcl` の Darwin 分岐：フォントと表示スケーリング

Windows 版が更新された場合は、共有コアを上書きコピーするだけで追従できることが目標である。

## 2. 必要だった対応

### 2.1 インストーラの配置解決（commit 12d2853）

- 症状：clone したリポジトリで `macos/setup_mac.command` を実行すると、本体が見つからず即終了した
- 原因：setup が「スクリプトのあるフォルダ＝パッケージルート」と決め打ちしていたが、リポジトリ内では本体は隣の `interstellar-console-windows/interstellar-console/` にある。また、パッケージ生成側（`src/mk_pkg.sh`）の `MACOS_DIR` 既定値が実在しない `src/macos` を指していたため、配布パッケージにも Mac 用ファイルが同梱されなかった
- 対応：setup 冒頭でスクリプト位置を確定し、配布パッケージ内とリポジトリ内の両配置を解決するようにした。`mk_pkg.sh` の `MACOS_DIR` 既定値は `../../../macos` に修正した

### 2.2 Tcl/Tk の入手と PATH（commit 92fc87a）

- macOS 標準の Tcl/Tk は 8.5 系であり、ISC が要求する 8.6 以上を満たさない。Homebrew の `tcl-tk@8`（8.6.17）を別途入れる必要がある
- Homebrew の tcl-tk は keg-only であり、実体は `/opt/homebrew/opt/tcl-tk@8/bin` にあって `/opt/homebrew/bin` にはリンクされない
- Finder から起動する `.app` はシェルの PATH を引き継がないため、ターミナルでは見える `tclsh` がランチャーからは見えず、システム標準の 8.5 を掴む問題があった
- 対応：setup が探索範囲に keg-only ディレクトリを加え、解決した `tclsh` のディレクトリを `tcl-path.txt` としてインストール先へ記録する。ランチャーは起動時にこのファイルを読み、PATH の先頭へ加える。ランチャー自身の PATH にも keg-only ディレクトリを追加した

### 2.3 ランチャー（make_launchers.sh）

- Windows の実行ファイル形式のランチャーの代わりに、`Info.plist` と bash スクリプトからなる `.app` バンドルを Desktop に4件生成する（ISC Navigator、ISC Dome、ISC GUI (Rescue)、ISC Remote）
- `LSUIElement` を有効にし、Dock にアイコンを出さない。アイコンは `src/` の `.ico` から `sips` / `iconutil` で `.icns` へ変換する
- エラーが画面に出ない形式であるため、デバッグ時はランチャー内のスクリプトをターミナルから直接実行してログを取るのが定石である

### 2.4 OS 依存処理の置換（system-proc.tcl）

| 処理 | Windows | Mac |
|---|---|---|
| OS 判定 | ― | `uname` が Darwin かどうか |
| Stellarium 実行ファイル | `.exe` のパス | `/Applications/Stellarium.app/Contents/MacOS/stellarium` |
| ユーザデータ領域 | `%APPDATA%\Stellarium` | `~/Library/Application Support/Stellarium` |
| Stellarium バージョン取得 | ― | `PlistBuddy` で Info.plist を読む（24.x は 24.4、それ以外は 25.4 として扱う） |
| プロセス終了 | `taskkill` | `pgrep -if` で探して `kill` |
| バックグラウンド起動 | Windows 形式の `exec` | `exec -ignorestderr … > /dev/null 2>&1 &` |
| ファイルマネージャで開く | `explorer` | `open` |
| ウィンドウ制御 | Win32 API 相当 | `osascript`（System Events）。アクセシビリティ権限が必要 |
| 日本語訳ファイルの配置 | ― | `ja.qm` を Stellarium 本体の `.app` 内へコピー（旧ファイルを `.old` に退避）し、`xattr -cr` で Gatekeeper の不整合を避ける |

### 2.5 表示・フォント（local-config.tcl の Darwin 分岐）

- フォントは Hiragino Sans へフォールバックする
- 表示スケーリングは 100 固定とし、Retina 環境での二重スケーリングを避ける
- ttk ボタンの扱いを Darwin 向けに調整する

### 2.6 Stellarium スクリプトエンジンの仕様差（commit 92fc87a、本対応の中心）

- 症状：Stellarium と ISC サーバは起動するのに、GUI が初期化の途中で終了し、「起動しない」ように見えた
- 失敗の連鎖：
  1. GUI 初期化で `getCurrentMinFps.ssc` が `localConfig.ssc` を読み、`getFlagDomeMode()` を呼ぶ
  2. `getFlagDomeMode.inc` は include されているのに、`ReferenceError: getFlagDomeMode is not defined` となる
  3. スクリプトが中断するため、結果ファイル `_tmp_currentMinFps.isc.txt` が生成されない
  4. Tcl 側の GUI が、取得できなかった `SafeInitFactor` を空の配列から読もうとして起動スクリプトごと終了する
- 原因：`.inc` の共通関数は「二重定義防止のガードの中で関数を宣言する」書き方をしていた

```javascript
if (typeof getFlagDomeMode === 'undefined') {
  function getFlagDomeMode() { … }
}
```

  古い世代の JavaScript エンジンでは、ブロック内で宣言した関数はスクリプト全体のスコープへ巻き上げられるため、この書き方で問題なかった。しかし Stellarium 25.4 のエンジン（Qt 6.9 の QJSEngine）は ECMAScript 2015 以降の仕様どおり、ブロック内での関数宣言をそのブロックの中だけで有効として扱う。include しても、if ブロックを抜けた時点で関数は定義されていない状態になる。実機での切り分けテストでも、現行形式は `typeof` が `undefined`、トップレベル宣言は `function` となることを確認した
- 対応：ガードと関数本体はそのままに、宣言を代入へ変えた

```javascript
if (typeof getFlagDomeMode === 'undefined') {
  getFlagDomeMode = function() { … };
}
```

  代入は、if が実行された時点でスクリプト全体のスコープへ関数をセットする動作であり、ブロックのスコープ規則に左右されない。古いエンジンでも意味は同じであるため、Windows 版とファイルを共有したまま両方で動く。対象は同形式の6件（`getFlagDomeMode`、`getFlagSaveAppLanguage`、`setFlagSaveAppLanguage`、`getFlagSkyImage`、`moveZoomToSelected`、`getStellariumVersionNumber`）
- 留意点：これは厳密には Mac / Windows の差ではなく、Stellarium（Qt）の版によるエンジン仕様の差である。Windows でも Stellarium 25.4 の環境では同条件になりうる

## 3. Windows との差分一覧

| 項目 | Windows | Mac |
|---|---|---|
| インストーラ | パッケージ同梱の手順 | `macos/setup_mac.command`（bash） |
| 配置先 | `%APPDATA%\Stellarium\scripts\interstellar-console` | `~/Library/Application Support/Stellarium/scripts/interstellar-console` |
| ランチャー | 実行ファイル形式 | `.app` バンドル（bash スクリプト＋Info.plist）を Desktop に生成 |
| Tcl/Tk | 既存の導入を前提 | Homebrew `tcl-tk@8`（8.6 以上）が必要。標準の 8.5 は不可 |
| Tcl/Tk の探索 | PATH 前提 | keg-only のため `tcl-path.txt` による記録と受け渡しが必要 |
| プロセス操作 | `taskkill` 等 | `pgrep` / `kill`（`system-proc.tcl` の Darwin 分岐） |
| ウィンドウ制御 | Win32 API 相当 | `osascript`。アクセシビリティ権限が必要 |
| フォント | 既定のフォント | Hiragino Sans へのフォールバック |
| 表示スケーリング | 既定 | 100 固定（Retina の二重スケーリング回避） |
| 本体への書き込み | ― | `ja.qm` 配置のため Stellarium の `.app` 内へ書き込む。書き込み権限がない場合は警告を出して続行する |
| 共有コア（`.tcl` / `.ssc` / `.inc`） | 共通 | 共通（Mac 専用フォークなし） |

## 4. Windows 版アップデートへの追従方針

- 共有コアは上書きコピーで追従する。Mac 側の差分は `macos/`、`system-proc.tcl` の OS 分岐、`local-config.tcl` の Darwin 分岐に閉じ込める
- 共有ファイルに手を入れる必要がある場合は、今回の `.inc` のように「旧来のエンジンでも新しいエンジンでも同じ意味になる書き方」を選ぶことを原則とする

## 5. 残件・既知の問題

- Windows 側の回帰確認：`.inc` は共有ファイルであるため、Windows 実機で通常起動することを1回確認する（代入形式は標準的な JavaScript であり、影響はない見込み）
- `localConfig.ssc` の二重 include が絡むとみられる `SyntaxError: Identifier lang has already been declared` が、初期化中の1スクリプトで残っている。初期化は継続し完走するため致命的ではないが、そのスクリプトの後半が実行されていない可能性がある
- Dome モード（`-dome`）の Mac 実機確認は未実施である（確認済みは Navigation モード）

## 6. 環境確認スクリプト

本書の要件が満たされているかは、`macos/check_mac_env.sh` で機械的に確認できる。今回の不具合のように「ファイルはあるのに動かない」状態を、起動前に切り分けるためのものである。

- 使い方：`bash macos/check_mac_env.sh [--live | --static]`。FAIL が1件でもあれば終了コード 1 を返す
- 静的確認（グループ A / B）：OS とアーキテクチャ、Stellarium の版、Tcl/Tk 8.6 以上の解決、配置先の必須ファイル、`.inc` 6件が代入形式であること、`tcl-path.txt` の指す先、Desktop ランチャー4件、星座絵、ja.qm、config.ini の RemoteControl 設定（`autostart = true`）
- 実動確認（グループ C、Stellarium 起動中のみ）：RemoteControl の応答、テスト用スクリプトで `getFlagDomeMode` の `typeof` が `function` になること（2.6 の不具合の確定テスト）、`getCurrentMinFps.ssc` を実行して結果ファイルに `SafeInitFactor` が新たに書かれること

## 付記 ― 経緯

| 日付 | 内容 | commit |
|---|---|---|
| 2026-11-03 | Antigravity による Mac 移植（`system-proc.tcl` の新設、`macos/` の追加） | 5f155d3 |
| 2026-11-20 | setup のパッケージルート解決と `mk_pkg.sh` の `MACOS_DIR` を修正。診断ログ手順書を追加 | 12d2853 |
| 2026-11-21 | 実機ログと切り分けテストでエンジン仕様差を確定。`.inc` 6件の代入形式化と Tcl/Tk パスの対応を実施し、Mac 実機で動作を確認 | 92fc87a |
