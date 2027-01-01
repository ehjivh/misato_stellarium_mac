# Interstellar Console Native（Mac ネイティブ版、フェーズ3）

Windows / Tcl/Tk 版 Interstellar Console（ISC）の GUI 層を、Swift / SwiftUI で macOS ネイティブアプリとして再実装したプロジェクトです。  
既存の `.ssc` / `.inc` スクリプト仕様を変更せずにそのまま利用する前提で、**フェーズ3（Selection 系全コントロール結線・`objects_*.txt` 読込・HTML 整形・日時 GUI・Media GUI）** まで実装しています。

---

## 動作要件

- **OS**: macOS 14（Sonoma）以降
- **アーキテクチャ**: Apple Silicon（arm64）
- **ツールチェーン**: Swift 5.9 以上（Swift Package Manager）
- **外部依存**: なし（Apple 標準フレームワーク `Foundation` / `SwiftUI` / `AppKit` / `Combine` / `Network` / `Darwin` のみ）

---

## ビルド・実行方法

Xcode プロジェクトは使用せず、Swift Package Manager でビルド・実行します。

```bash
cd mac-native
swift build
swift run InterstellarConsole
```

起動モードを引数で指定する場合：

```bash
# Navigator モード（Host・通常操作）
swift run InterstellarConsole --mode navi

# Dome モード（Host・ドーム投影 UI）
swift run InterstellarConsole --mode dome

# GUI (Rescue) モード（Host・既存 Stellarium への救済接続前提）
swift run InterstellarConsole --mode gui

# Remote モード（非 Host・ローカル 8091 サーバ自動起動なし、「終」ボタン非表示）
swift run InterstellarConsole --mode remote
```

`--mode=dome` のようにイコール形式でも指定できます。また、起動後は上部状態バーの「モード」メニューまたはアプリメニューバーの「モード切替」から切り替えられます。

---

## インストーラー（DMG）

SwiftPM でビルドした実行ファイルを `Interstellar Console Native.app` へ組み立て、`/Applications` へのシンボリックリンクを同梱した配布用 DMG を生成できます。

### 成果物の命名規則

```
mac-native/dist/InterstellarConsole-<version>-macos.dmg
```

既定バージョンは `0.1.0` です。先頭に `v` を付けて指定した場合（例: `v0.1.0`）は自動的に取り除かれ、`InterstellarConsole-0.1.0-macos.dmg` になります。

### 生成手順（macOS 上）

```bash
cd mac-native
./packaging/build-dmg.sh
```

バージョンやビルド方式を指定する場合：

```bash
# バージョンを指定（環境変数 VERSION でも指定可）
./packaging/build-dmg.sh --version 0.2.0

# Universal バイナリ（arm64 + x86_64）を生成
./packaging/build-dmg.sh --version 0.2.0 --universal

# 出力先ディレクトリを変更
./packaging/build-dmg.sh --output-dir /path/to/out
```

- 既定の `CFBundleIdentifier` は `jp.misato.interstellar-console-native` です（`ISCInfoServer.swift` の `DispatchQueue` ラベルと統一しています。別ドメインで配布する場合は `--bundle-id` または環境変数 `BUNDLE_IDENTIFIER` で上書きできます）。
- SwiftPM のビルドキャッシュや `.app` のステージングは一時ディレクトリで行われるため、作業ツリーには生成した DMG 以外残りません。
- アプリアイコン `mac-native/packaging/AppIcon.icns` は配置済みであり、`./packaging/build-dmg.sh` 実行時に `Interstellar Console Native.app` へ自動的に組み込まれます（別のアイコンを使う場合は環境変数 `APP_ICON_PATH` で上書きできます）。

### インストール手順

1. 配布された `InterstellarConsole-<version>-macos.dmg` をダブルクリックしてマウントします。
2. 開いたウィンドウ内の `Interstellar Console Native.app` を `Applications` フォルダへドラッグ＆ドロップします。
3. DMG ボリュームを取り出し、アプリケーションフォルダから `Interstellar Console Native` を起動します。

### 未署名・未公証ビルドを開く場合（Gatekeeper 警告への対処）

既定では ad-hoc 署名（`codesign --sign -`）かつ未公証のため、macOS の Gatekeeper によって起動がブロックされることがあります。配布元を信頼できる場合に限り、次のいずれかの方法で開いてください。

1. **Finder から開く**：アプリケーションフォルダ内の `Interstellar Console Native.app` を右クリック（Control＋クリック）し、メニューから「開く」を選択します。確認ダイアログでも「開く」を押します。
2. **システム設定から許可する**：一度起動がブロックされた後、「システム設定」→「プライバシーとセキュリティ」を開き、画面下部に表示される `Interstellar Console Native` の「このまま開く」をクリックします。

### 署名・公証を行う場合（Developer ID 配布）

Gatekeeper 警告を出さずに一般配布するには、以下の前提が必要です。

- Apple Developer Program への加入
- `Developer ID Application` 証明書の取得とキーチェーンへのインストール
- 公証（notarization）用の App 用パスワードの発行（`account.apple.com`）

事前に `notarytool` のキーチェーンプロファイルを作成します：

```bash
xcrun notarytool store-credentials "<プロファイル名>" \
  --apple-id "<Apple ID>" \
  --team-id "<Team ID>" \
  --password "<App 用パスワード>"
```

プロファイル作成後、環境変数 `CODESIGN_IDENTITY` と `NOTARY_PROFILE` を指定して実行すると、Developer ID 署名（hardened runtime 有効）・公証・チケットのステープルまで一括で完了します。

```bash
CODESIGN_IDENTITY="Developer ID Application: <組織名> (<Team ID>)" \
NOTARY_PROFILE="<プロファイル名>" \
./packaging/build-dmg.sh --version 0.2.0
```

`NOTARY_PROFILE` を指定しない場合は公証工程をスキップし、上記の手順のみ表示して終了します。

### GitHub Actions での自動生成

ワークフローはリポジトリ直下の `.github/workflows/mac-native-build.yml`（Build Mac Native DMG、macos-15）へ配置済みです。案ファイルの正本は [packaging/github-actions-build.yml](packaging/github-actions-build.yml) であり、修正時は配置済みワークフローと両方へ同じ変更を入れてください。

- `macos-15` ランナーで `swift build`（`Tests/` があれば `swift test`）と DMG 生成を実行し、DMG を Artifact としてアップロードします。`main` への push（`mac-native/` 変更時）と Pull Request で自動実行されます。
- タグ `v*` を push すると、GitHub Release へ DMG を添付します。手動実行（`workflow_dispatch`）の入力は `publish_release`（切り替え、既定オフ。オンで Release への添付まで行います）、`release_version`（`v` 付き・なし両対応）、`prerelease`（切り替え、既定オン）です。Release 本文は固定文面であり、生成ノートは使いません。
- 以下の GitHub Actions Secrets が未設定でも、ad-hoc 署名の DMG が生成されます。署名・公証を有効化したい場合のみ登録してください。
  - `APPLE_DEVELOPER_CERTIFICATE_P12_BASE64`
  - `APPLE_DEVELOPER_CERTIFICATE_PASSWORD`
  - `CODESIGN_IDENTITY`
  - `APPLE_ID`
  - `APPLE_APP_SPECIFIC_PASSWORD`
  - `APPLE_TEAM_ID`

---

## アーキテクチャ概要

- **コマンド生成・整形・読込**: `Services/StellariumCommands.swift`
  - `misato-gui.tcl` に準拠した `.ssc` / `direct` コマンド列生成、星座英語名変換（`Bootes` 二重送信、`アルゴ船座` 4星座対応）、アステリズム選択/解除、星個別ラベル CSV 読込
  - `selectioninfo` HTML 整形（`<hr>` 67文字罫線、改行化、`<sup>`/`<sub>`、タグ除去、ギリシャ文字等のエンティティ展開）
  - `objects_*.txt` / `list_fov-circular.txt` の探索・読込（設定 IO ディレクトリ → `<io>/scripts/<scriptDir>` → 絶対パス `<scriptDir>` → `~/Library/Application Support/Stellarium/scripts/<scriptDir>` → カレントディレクトリ）
- **直列コマンドキュー**: `ViewModels/AppViewModel.swift`
  - `.ssc` と `direct` の混在コマンド列を 1 件ずつ順序送信し、Stellarium の `direct` 1 行制約を遵守（エラー時は残キュー破棄）
- **日時 / メディア純粋ロジック**: `Services/DateMediaCommands.swift`
  - 日時調整・正規化、サニタイズ、`_tmp_SunPlanetsTime.isc.txt` / `_tmp_MoonTime.isc.txt` CSV パース（全 `-` バグ対策含む）、スケジューラフラグ判定、`list_start-time.txt` パース、`list_sky-image.txt` パース/パス解決/`core.loadSkyImage`・`core.removeSkyImage`・Solo 切替・全Off 命令生成
- **Stellarium クライアント（ポート 8090）**: `Services/StellariumClient.swift`
  - `POST /api/scripts/run`（`id=<scriptDir>/<file>.ssc`、`/` はそのまま送信）
  - `POST /api/scripts/direct`（`code=<1行スクリプト>`、`(`・`)`・引用符等はそのまま送信、複数行は送信拒否）
  - `GET /api/main/status`（JSON オブジェクト検証＋バージョン差異に強い Optional デコード）
  - `fetchInfoServerText`（`stellariumBaseURL` のホスト + `infoServerPort` に対する 5 秒タイムアウト GET）
- **ISC Info Server 互換サーバ（ポート 8091）**: `Services/ISCInfoServer.swift`
  - `GET /` → `ok\r\n`（疎通確認）
  - `GET /new_remote_id` → `isc_remote/1..9` による IP 単位の排他割当（IPv4-mapped IPv6 を IPv4 正規化）
  - `GET /<path>` → 設定ルートディレクトリ配下の結果ファイル等をバイナリ透過＋CRLF→LF 正規化で配信（パストラバーサル拒否、`Content-Length` 付与）
  - 非 `GET` メソッド → `501 Not Implemented Error`
- **設定の永続化**: `Services/SettingsStore.swift`
  - 保存先: `~/Library/Application Support/Stellarium/isc-mac-native/settings.json`
  - 既存の `config.ini` や `initialSettings.isc.txt` とは衝突しません。

---

## 現在の到達範囲と Mac 実機での確認手順

### 実装済み（フェーズ3時点）
- Tcl 版全18ファイル・全タブ・全パネル・`date-gui` / `media-gui`・起動モード4種の棚卸し正本（[INVENTORY.md](INVENTORY.md)）
- ダークテーマ（通常ボタン背景 `#383838`・文字 `#ff6060`、選択中タブ `#d08000`・黒文字、`labelframe` 風グループ枠）
- 上部バー（`GUI` / `Selection` 8タブ）、中央マルチカラムパネル、下部バー（`Log / Send or Exec an SSC` / `Options`）
- `StellariumClient`（8090）による `main/status` 取得、`.ssc` 実行、`direct` 1行送信、および `AppViewModel` の直列コマンドキュー
- 実結線済み Selection 系コントロール（`misato-gui.tcl` 準拠）：
  - `General`（初期設定、時刻レート、太陽系・光害、大気、天の川光量、星表現、流星群名/ZHR、方角、風景、VIEW、場所、最小FPS）
  - `Constellation`（初期値、名称、線、絵 `Off`/`1`〜`5`、境界線、アステリズム、星座選択、黄道帯、恒星名称）
  - 季節別 4 パネル（星座 `SET`/`Unset`、アステリズム `SET`/`Unset`、恒星個別ラベル `全Off`/`全ON`/各星 `ON`/`Off`）
  - `Solar System`（初期値、表示、天体名称、軌道、地球軌道、表示サイズ、名称個別10天体）
  - `Objects` / `Objects 1` / `Objects 2`（位置表示、カタログ選択 NGC/IC/M、ヒント/ラベル、写真表示、リセット、天体選択＋500ms後 `main/status` 再取得、移動&ズーム10種、視野円 Off/ON/`list_fov-circular.txt` 4列、`objects_*.txt` 6ファイル 3列読込・動的ボタン生成）
  - `Grid Lines`（初期値、座標線表示、高度方位、黄経/黄緯、黄道、赤経/赤緯、天の赤道、太陽日周運動、銀経/銀緯、銀河面）
  - `Object Info`（`main/status` 要約、HTML 整形済み `selectioninfo`、生 JSON、動作ログ、整形済みテキストのクリップボードコピー）
  - `Configuration`（GUI & Info of Screen、Display Gamma、Projection Mode、Disk Viewport、View FOV、Viewport X/Y、View Altitude/Azimuth、接続・サーバ設定と JSON 永続化）
- 下部バー：`Clr`、`Date`（直近設定日時の `core.setDate` 挿入）、`Doc`（URL 循環表示）、`EXEC`（URL は送信拒否）、`Lang`（`core.setAppLanguage`、`KANA`→`ja_JP`）
- `ISCInfoServer`（8091）の内蔵起動・停止・再起動と `iscserv.tcl` 互換エンドポイント
- 日時 GUI（`Views/Panels/DatePanelView.swift`、`date-gui.tcl` 準拠シート）：
  - `Date Time Info`：シート表示中 500ms 周期で `main/status`（サイレントポーリング）からスクリーン日時・場所・UTC を更新。Host は時刻変化時に `getSunPlanetsTime.ssc` / `getMoonTime.ssc` を実行し、`_tmp_SunPlanetsTime.isc.txt` / `_tmp_MoonTime.isc.txt` を 8091 GET（`stellariumBaseURL` のホスト + `infoServerPort`、5秒タイムアウト）して表示更新（カウンタファイル `_tmp_count_*.isc.txt` 書出）。Remote は同カウンタを監視して再取得
  - `Set Date Time`：入力欄クリック/`+/-`/PC `SET`/ユーザ時刻で入力モード ON、`即送信`、`SEND`、`取消`、年（1000/100/10/1）・月（10/1）・日（10/1）・時（10/1時間）・分（10/1分）・秒（10/1秒）の桁別 `+/-` ボタン（UTC グレゴリオ暦で繰り上がり・借り・月末/年クランプ）。送信は `core.setDate("YYYY-MM-DDTHH:MM:SS","local")` の direct 1 行（Host かつ光害制御 ON 時は 250ms 後に `updateLightMoonPollution.ssc` を実行）
  - `Planets Rise/Transit/Set`：コンパクト表示（`詳`・金/木/土の出没）と詳細表示（水〜海の出/南中/没、`コンパクト表示`）の切替
  - `PC Info`：PC 日付時刻ライブ表示、日付 `SET` / 時刻 `SET`
  - `Scheduling / Automatic Parameter Adjustment`（Host 時のみ表示・動作）：`薄明・月明・光害を制御` / `朝薄明で太陽系ON` の 2 チェック状態保持と、IO ディレクトリ（`infoServerRootPath`）直下へのフラグファイル（`flag_light_moon_pollution` / `flag_astronomical_dawn`）作成・削除のみ実施（クローズ時は削除。常駐スケジューラ本体はフェーズ4、既存の `isc-scheduler` と互換）
  - `List of User's Time`：ローカル探索経路から `list_start-time.txt` 読込（不在/0件時は `NOW` と `20:00`）、`本日日付も送信` チェック、プリセット押下で即送信（`編集` はフェーズ4スタブ）
- Media GUI（`Views/Panels/MediaPanelView.swift`、`media-gui.tcl` 準拠シート）：
  - Host 時初期化：`<infoServerRootPath>/media/list_sky-image.txt` が存在する場合のみ `<infoServerRootPath>/list_sky-image.txt` へ上書きコピー（無ければコピーせずログに出して 8091 GET を試行）
  - `Sky Image`：8091 GET で `list_sky-image.txt` を読込（6列未満・`#`・空行無視、相対パスは `<scriptDirectoryName>/media/<filename>`、絶対パス・ドライブレターは `\`→`/`、既定 `rotation=0` / `minRes=2.5` / `maxBright=-14`）。チェック ON/OFF で `core.loadSkyImage` / `core.removeSkyImage` を直列キュー送信
  - `1つだけ表示`（Solo）、`全Off`、`再読込`、`編集`（Host 時のみ表示・フェーズ4スタブ）、下部 Log 欄、`フォルダを開く`（Host 時のみ表示、`NSWorkspace` で `<infoServerRootPath>/media` または `<infoServerRootPath>`）
  - クローズ時：表示中の Sky Image を全て `core.removeSkyImage` で解除し、ログへ記録（`destroy_media_gui` 準拠）

### Mac 実機での動作確認手順
1. Stellarium（RemoteControl プラグイン有効、ポート 8090）を起動します。
2. 本アプリを起動し（既定 `--mode navi`）、上部の **Reload** ボタンまたは「情報」タブの **Reload** を押して `main/status` の取得・要約表示・生 JSON 表示を確認します。
3. 下部バーの入力欄に `getCurrentSettings_0.ssc`（末尾 `.ssc` は `scripts/run`）または `core.setTimeRate(0)`（それ以外は `scripts/direct`）を入力し、**EXEC** または Return キーで実行します。
4. 別ターミナルで内蔵 ISC Info Server（ポート 8091）の応答を確認します：
   ```bash
   curl -i http://localhost:8091/
   curl -i http://localhost:8091/new_remote_id
   ```
5. 「設定」タブで設定変更後に **設定を保存** を押し、アプリ再起動後も `settings.json` から復元されることを確認します。

---

## 既知の制限

- **実機未検証**: Mac 実機での起動・ウィンドウ表示および Stellarium との実通信検証は**未実施**です。また Linux 作業環境には `swiftc` が無いため、フェーズ3変更分のビルド確認は CI（`macos-15`）で実施する前提です。
- **日時 GUI の一部未結線**: グリッドライン自動更新 `.ssc` 4 本（`updateEclipticDateLabels.ssc` 等）は参照正本に本体が無いため未結線です。また `Scheduling` はフラグファイル（`flag_light_moon_pollution` / `flag_astronomical_dawn`）の作成・削除のみ行い、常駐監視ループ（`isc-scheduler` 相当）はフェーズ4対象です。
- **Media GUI のコピー元パス**: Host 時初期化では `<infoServerRootPath>/media/list_sky-image.txt` をコピー元とし、無ければコピーせずログに出して 8091 GET を試行します。
- **フェーズ4未対応**: Stellarium 本体の起動・終了管理、`config.ini` 準備（`isc-prepare` 相当）、スケジューラ（`isc-scheduler` 相当）、時計オーバーレイ（`date-monitor`）、黒マスク（`black-mask`）、Dome モードの `方角切替`、`終` ボタンの待機/終了メニュー、設定ファイル・`objects_*.txt`・`list_fov-circular.txt`・`list_start-time.txt`・`list_sky-image.txt` の `編集`、設定パネルの `フォルダを開く`、Remote 接続先選択ダイアログと ID 自動取得、日英多言語切替は未実装です。
- **URL 送信ガード**: 下部バーの `Doc` ボタンで表示された `http://` / `https://` URL は、誤送信防止のため **EXEC** 時に Stellarium へ送信せずログ案内のみ行います。
