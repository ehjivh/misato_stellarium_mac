# Interstellar Console for macOS (Apple Silicon)

Stellarium 操作用ソフト「Interstellar Console (ISC)」の macOS 版です。
Windows 版とコアスクリプト（`.tcl` / `.ssc` / `.inc`）を共有し、OS 依存処理は `system-proc.tcl` に集約しています。
設計の詳細は [仕様書案.md](仕様書案.md) を参照してください。

## 動作環境

- Apple Silicon Mac / macOS Sonoma 以降
- Stellarium v25.4 または v24.4（macOS 公式ビルド、`/Applications/Stellarium.app`）
- Tcl/Tk 8.6 以上（macOS 標準の 8.5 系は不可）
  ```sh
  brew install tcl-tk
  brew install --cask font-ipaexfont   # 任意。無ければ Hiragino Sans を使用
  ```

## ディレクトリ構成

```
interstellar-console-windows/   Windows 版ソース（macOS と共通のスクリプトを含む）
  interstellar-console/
    system-proc.tcl             OS 依存処理（Windows / macOS 分岐）
    exec_isc.tcl                起動スクリプト (-navi / -dome / -kill / -gui-only / -rescue)
    src/mk_pkg.sh               パッケージ作成スクリプト
macos/
  setup_mac.command             インストーラ
  make_launchers.sh             ランチャー (.app) 生成
```

## インストール

パッケージのルート（`interstellar-console/`、`art/`、`VERSION.txt` がある場所）で次を実行します。

```sh
chmod +x setup_mac.command make_launchers.sh
./setup_mac.command          # 言語を指定する場合: ./setup_mac.command ja
```

実行内容:

1. Stellarium / Tcl / curl の確認と Stellarium のバージョン判定
2. `~/Library/Application Support/Stellarium/` 配下へスクリプト・星座絵・風景データをコピー
3. 天の川テクスチャの選択ダイアログ表示と配置
4. `ja.qm` を `Stellarium.app` 内へバックアップ付きで配置し、`xattr -cr` を実行
5. デスクトップにランチャーを作成

`.app` 内に書き込むため、権限エラーになる場合は `sudo` で実行してください。

## 使い方

デスクトップのランチャーをダブルクリックします。

| ランチャー | 内部コマンド |
| --- | --- |
| ISC Navigator | `exec_isc.tcl -navi` |
| ISC Dome | `exec_isc.tcl -dome` |
| ISC GUI (Rescue) | `exec_isc.tcl -rescue -gui-only` |
| ISC Remote | `wish misato-gui.tcl` |

ターミナルから実行する場合:

```sh
cd "$HOME/Library/Application Support/Stellarium/scripts/interstellar-console"
tclsh exec_isc.tcl -navi     # 全プロセス終了は -kill
```

Finder から起動したアプリは `/opt/homebrew/bin` を `PATH` に持たないため、ランチャーが `PATH` を設定します。
Tcl が別の場所にある場合は `tcl-path.txt` にディレクトリを 1 行ずつ書いてください。

## 注意事項

- Stellarium ウィンドウの最小化・前面化・最大化は AppleScript（System Events）で行います。**システム設定 > プライバシーとセキュリティ > アクセシビリティ** で許可が必要です。
- プロセスの終了は `pgrep` で実行ファイル名（`tclsh` / `wish` / `stellarium`）を探して `kill -9` します。
- `.tcl` ファイルは UTF-8（LF 改行）です。

## パッケージ作成

```sh
cd interstellar-console-windows
./interstellar-console/src/mk_pkg.sh <ソースディレクトリ名> <バージョン>
```

Windows 用 ZIP に加えて `interstellar-console_macos_<バージョン>.zip` が作成されます。
`setup_mac.command` の場所は環境変数 `MACOS_DIR` で変更できます（既定値はリポジトリの `macos/`）。

## Mac 版のパス修正と診断ログ

2026-11-20 に、リポジトリ内での実行時にパスが解決できない問題を2件修正しました。

- `macos/setup_mac.command`: パッケージルートの解決方法を変更し、リポジトリの `macos/` から実行しても隣の `interstellar-console-windows/` を正しく参照します。ランチャー生成もスクリプトと同じフォルダを優先します。
- `interstellar-console-windows/interstellar-console/src/mk_pkg.sh`: `MACOS_DIR` の既定値をリポジトリの `macos/` に修正し、macOS フルパッケージの ZIP に `setup_mac.command` と `make_launchers.sh` が入るようにしました。

修正の詳細と、Mac 実機での診断ログの取得手順は [Mac版パス修正と診断ログ手順書.md](Mac版パス修正と診断ログ手順書.md) を参照してください。

## Windows 版更新への追従

Windows 版の `.tcl` / `.ssc` / `.inc` / `.txt` / `images/` / `media/` などを上書きし、`mk_pkg.sh` を実行します。
ただし `system-proc.tcl` と、そこで追加した関数を呼び出している箇所（`exec_isc.tcl` など）は、上書き前に差分を確認してください。

## 動作確認の手順（実機）

1. `wish local-config.tcl` / `wish misato-gui.tcl` を起動し、フォント・ボタン配色・Retina でのサイズを確認
2. `tclsh isc-prepare.tcl` で `config.ini` が生成されること、続けて `iscserv.tcl`（8091）と Stellarium（8090）の連携を確認
3. Navigation / Dome 切替、ウィンドウ制御、`-kill` による全プロセス終了を確認

## ライセンス

GPL。`LICENCE.interstellar-console.txt` と `LICENCE.art.txt` を参照してください。

