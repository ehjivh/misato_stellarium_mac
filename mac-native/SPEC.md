# Interstellar Console Native（Mac ネイティブ版）仕様書 v0.1

## 1. 目的

Windows 版 Interstellar Console（ISC）の Tcl/Tk 製 GUI を、macOS ネイティブアプリとして再実装する。
UI と機能は Tcl 版と同等を目指す。既存の Tcl 版（`interstellar-console-windows/`、`macos/`）は変更しない。
本フォルダ `mac-native/` がネイティブ版の置き場所である。

## 2. 前提と規模

- 対象は Tcl 層の置き換えである。Stellarium 内で動く `.ssc` / `.inc` スクリプト（87件）は共有のまま使う
- Tcl 版の規模：`misato-gui.tcl` 6,581行（94 proc）、`date-gui.tcl` 2,177行、`media-gui.tcl` ほか計18ファイル約44万バイト。GUI から呼ばれる `.ssc` は64種類
- したがって完全な同等化は複数フェーズに分ける。一度に全てを作らない

## 3. 技術選定

- 言語／UI：Swift 5.9 以上、SwiftUI（必要に応じて AppKit を併用）
- ビルド：Swift Package Manager（`Package.swift`）。Xcode プロジェクトファイルは生成しない
- 対応 OS：macOS 14（Sonoma）以降、Apple Silicon
- 外部依存：Apple 標準フレームワークのみ（Foundation、SwiftUI、Network）。サードパーティ依存は入れない
- コード内コメントと README は日本語で書く

## 4. アーキテクチャ

```
[Mac ネイティブアプリ] --HTTP 8090--> [Stellarium RemoteControl]
        |                                   |
        |  POST /api/scripts/run            | .ssc / .inc を実行
        |  POST /api/scripts/direct         v
        |  GET  /api/main/status     [scripts/interstellar-console/]
        |
        +-- HTTP 8091 サーバ（ISC Info Server 互換）
            .ssc の結果ファイル配信、/new_remote_id 等
            （既存 .ssc と Kindle ISC Remote がそのまま使える互換性を保つ）
```

- 起動モードは Tcl 版ランチャー4件に対応する：Navigator / Dome / GUI (Rescue) / Remote。
  コマンドライン引数またはアプリ内のモード選択で切り替える
- Stellarium の起動・終了、config.ini の準備（isc-prepare 相当）、スケジューラ（isc-scheduler 相当）も
  ネイティブ側の責務とする。ただしフェーズ1では骨格のみでよい
- 設定の保存先は `~/Library/Application Support/Stellarium/` 配下の既存配置と衝突しない形にする

## 5. UI の同等性

- ダークテーマを既定とする。Tcl 版の実測値：通常ボタン背景 `#383838`・文字 `#ff6060`、
  選択中は背景 `#d08000`・黒文字
- labelframe によるグループ化と、「Selection」内のボタン列タブという構造を再現する
- 細部の同等性は、フェーズ1で作成する棚卸し表（INVENTORY.md）を正本として段階的に詰める

## 6. フェーズ計画

### フェーズ1（完了）：棚卸しと骨格
1. `INVENTORY.md`：Tcl 版 GUI の画面要素・機能を棚卸しし、ネイティブ版の画面構成へ対応付ける。
   未対応項目も含め、全項目を列挙する（対応済み／未対応の別を明記）
2. Swift Package の骨格：アプリエントリ、メインウィンドウ（パネルとタブの配置）、
   ダークテーマの適用
3. Stellarium クライアント：8090 への `scripts/run`、`scripts/direct`、`main/status` の実装
4. ISC Info Server（8091）：結果ファイル配信と `/new_remote_id` の互換実装
5. 設定の永続化（JSON ファイル）
6. `README.md`：ビルド方法（`swift build` / `swift run`）、起動モード、既知の制限

### フェーズ2（完了）：Selection 系コントロールの結線
1. `Services/StellariumCommands.swift`：コマンド生成・HTML 整形・`objects_*.txt` / `list_fov-circular.txt` / `_tmp_starLabels.isc.txt` 読込・星座英語名変換の純粋関数群
2. `AppViewModel`：`.ssc` / `direct` 混在の直列コマンドキュー、天体選択後の `main/status` 再取得、星個別ラベル制御、言語切替連携
3. Selection 系全パネル（`General`、`Constellation`、季節別4種、`Solar System`、`Objects` / `Objects 1` / `Objects 2`、`Grid Lines`、`Object Info`、`Configuration`）と下部バー（`Date` / `Doc` / `EXEC` / `Lang`）の結線
4. `Object Info` の `selectioninfo` HTML 整形（67文字罫線、改行化、タグ除去、ギリシャ文字等のエンティティ展開）

### フェーズ3（完了）：日時 GUI とメディア GUI
1. `Services/DateMediaCommands.swift`：日時調整・正規化、サニタイズ、`_tmp_SunPlanetsTime.isc.txt` / `_tmp_MoonTime.isc.txt` パース、スケジューラフラグ判定、`list_start-time.txt` / `list_sky-image.txt` パースとコマンド生成の純粋関数群
2. `Services/StellariumClient.swift` / `ViewModels/AppViewModel.swift`：8091 GET ヘルパー、サイレントポーリング、カウンタ書出、フラグファイル管理、Host 時 `list_sky-image.txt` コピー、Finder 起動
3. `Views/Panels/DatePanelView.swift` / `Views/Panels/MediaPanelView.swift`：`date-gui.tcl` / `media-gui.tcl` 準拠のシート UI（スタブ2ファイルを置換）。常駐スケジューラ本体とグリッド自動更新 `.ssc` 4 本はフェーズ4／正本不在のため対象外

### フェーズ4（完了）：スケジューラ、リモート、Dome モードの詳細
1. `Services/Phase4Commands.swift`（`Foundation` のみ）：`config.ini` 差分追記・冪等変換、スケジューラ判定、`black-mask` / `date-monitor_conf.txt` / `list_host.txt` / `/new_remote_id` パース、Dome 方角コマンド生成、時計モード、日英辞書、macOS コマンド仕様生成
2. `Services/Phase4Services.swift`（`AppKit` + `Foundation`）：`IscScheduler`、`StellariumPreparer`、`ProcessControl`、`EditorService` / 内蔵 `NSTextView` エディタ、`ClockWindowController`、`BlackMaskWindowController`
3. `Views/Panels/Phase4Sheets.swift`：`StandbyExitMenuSheet`、`RemoteHostSelectionSheet`、`WindowCloseInterceptor`
4. 安全側既定（Qt 版同一）：`schedulerEnabled=false`、`prepareOnStartup=false`、`manageStellariumProcess=false`、`uiLanguage="ja"`、`stellariumExecutablePath=""`、`blackMaskSpec=""`
5. `DatePanelView` の遅延カウンタ（`== 2`）でグリッド更新 `.ssc` 4 本を結線。各パネルの編集ボタン・Dome 方角切替・時計・待機/終了メニュー・Remote 接続先/ID/追従・日英切替を実結線

## 7. 制約

- `reference/`（Tcl 版ソースの参照コピー）は読むだけであり、変更しない
- 新規コードはすべて `mac-native/` 配下に置く
- 既存の `.ssc` / `.inc` の仕様変更を前提にしない。互換性が崩れる提案は INVENTORY.md の
  未決事項として記録し、実装には入れない

## 8. 配布方式

- **配布形式**：SwiftPM のリリース実行ファイルから `Interstellar Console Native.app` バンドルを組み立て、`/Applications` へのシンボリックリンクを同梱した DMG 形式で配布する（命名規則：`InterstellarConsole-<version>-macos.dmg`）。組み立てスクリプトは `mac-native/packaging/build-dmg.sh` に置く
- **Bundle Identifier**：既存コード（`ISCInfoServer.swift` の `DispatchQueue` ラベル）に合わせ、既定値を `jp.misato.interstellar-console-native` とする。別ドメインで配布する場合は引数 `--bundle-id` または環境変数 `BUNDLE_IDENTIFIER` で上書き可能にする
- **対応アーキテクチャ**：Apple Silicon（`arm64`）を既定とする。Intel Mac との互換性が必要な場合に備え、`--universal` オプションで `arm64` + `x86_64` を `lipo` 結合できる構成とする
- **署名・公証**：当面は ad-hoc 署名（`codesign --force --deep --sign -`）を既定とし、公証は将来対応とする。ただしスクリプトおよび CI ワークフローは、環境変数（`CODESIGN_IDENTITY` / `NOTARY_PROFILE`）または GitHub Actions Secrets が設定された場合に Developer ID 署名（hardened runtime 有効）・`notarytool` 公証・`stapler` へ切り替わる構成にしておく
- **CI 自動化**：GitHub Actions ワークフロー案を `mac-native/packaging/github-actions-build.yml` として管理する（リポジトリ直下 `.github/workflows/` への配置は別途実施）。タグ `v*` push 時の GitHub Release への DMG 添付（`permissions: contents: write`）に対応する
- **アプリアイコン**：`mac-native/packaging/AppIcon.icns` を配置済みとし、`mac-native/packaging/build-dmg.sh` 実行時に `Interstellar Console Native.app` へ自動的に組み込む（環境変数 `APP_ICON_PATH` で差し替え可能）
