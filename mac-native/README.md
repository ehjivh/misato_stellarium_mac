# Interstellar Console Native（Mac ネイティブ版、フェーズ4）

Windows / Tcl/Tk 版 Interstellar Console（ISC）の GUI 層を、Swift / SwiftUI + AppKit で macOS ネイティブアプリとして再実装したプロジェクトです。  
既存の `.ssc` / `.inc` スクリプト仕様を変更せずにそのまま利用する前提で、**フェーズ4（`isc-prepare` / `isc-scheduler` / `date-monitor` / `black-mask` 相当、プロセス・ウィンドウ制御、内蔵/外部エディタ連携、グリッド更新 4 本、待機・終了メニュー、Remote モード詳細、Dome 方角切替、日英 UI 切替）** まで実装しています。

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

### 起動引数一覧

| オプション | 内容 |
| --- | --- |
| `--mode navi` | Navigator モード（Host・通常操作） |
| `--mode dome` | Dome モード（Host・ドーム投影 UI） |
| `--mode gui` | GUI (Rescue) モード（Host・既存 Stellarium への救済接続前提） |
| `--mode remote` | Remote モード（非 Host・ローカル 8091 サーバ自動起動なし、「終」ボタン非表示） |
| `--lang ja\|en` | UI 表示言語を指定（Stellarium 表示言語 `appLanguage` とは別） |
| `--no-fullscreen` | Dome モードでフルスクリーンを無効化し最大化を試行 |
| `--black-mask w,h,x,y` | 起動時に黒マスク最前面ウィンドウを表示 |
| `--enable-scheduler` | 内蔵常駐スケジューラ（0.25秒周期）を有効化 |
| `--prepare` | 起動時に `config.ini` 準備処理を実行 |
| `--manage-stellarium` | Stellarium プロセスの起動・終了管理を有効化 |
| `--kill` | 明示指定時のみ Stellarium プロセス（`stellarium` のみ対象）を終了して自身も終了 |

`--mode=dome` や `--lang=en` のようにイコール形式でも指定できます。また、起動後は上部状態バーの「モード」メニューまたはアプリメニューバーの「モード切替」から切り替えられます。

---

## インストーラー（DMG）

SwiftPM でビルドした実行ファイルを `Interstellar Console Native.app` へ組み立て、`/Applications` へのシンボリックリンクを同梱した配布用 DMG を生成できます。

- 成果物命名規則: `mac-native/dist/InterstellarConsole-<version>-macos.dmg`
- 既定 `CFBundleIdentifier`: `jp.misato.interstellar-console-native`
- ビルド手順・署名・公証・GitHub Actions 設定は既存の `packaging/` 配下およびリポジトリ直下の `.github/workflows/mac-native-build.yml` を参照してください。

---

## アーキテクチャ概要

- **フェーズ4純粋ロジック**: `Services/Phase4Commands.swift`（`Foundation` のみ依存）
  - `config.ini` 変換（不足項目のみ末尾追記・冪等・既存行不変、`isc-prepare.tcl` 準拠）、`initialSettings.isc.txt` パース、メジャーバージョン抽出
  - スケジューラ tick 判定（250ms 周期、位相 0=light、位相 1=dawn→light）
  - `black-mask`（`w,h,x,y`）・`date-monitor_conf.txt`・`list_host.txt`・`/new_remote_id`（1..9）パース
  - Dome 方角正規化・切替秒クランプ（0..99、既定 5）・`core.moveToAltAzi` 1 行生成（高度 >89.99999 丸め、NaN/非有限拒否）
  - 時計モード解釈、UI 言語双方向辞書（主要ラベル ja↔en）、macOS コマンド仕様生成（`--full-screen yes/no`、`pkill -x stellarium`、`osascript`、`open -a TextEdit`）
- **フェーズ4サービス群**: `Services/Phase4Services.swift`（`AppKit` + `Foundation`）
  - `IscScheduler`：250ms 周期 `Timer`、二重開始防止、フラグ（`infoServerRootPath` 直下）監視→`runScript`、開始時に既存フラグ不削除
  - `StellariumPreparer`：`~/Library/Application Support/Stellarium/config.ini` 読込→変換→変更時のみ書込（`config.ini.isc-backup` 初回バックアップ）、`stellarium_version.isc.txt` 書出
  - `ProcessControl`：`Process` 起動（実行ファイル不在・権限不足ログ）、`pkill` 終了・`osascript` ウィンドウ制御・TextEdit 起動の終了コード/stderr ログ
  - `EditorService` / `BuiltinTextEditorWindowController`：既存探索経路でファイル解決（不在時は中止）、外部 Editor ON 時は TextEdit、OFF 時は内蔵 `NSTextView` ウィンドウ（`保存 (⌘S)`・未保存クローズ確認・保存失敗ログ）。`NSWorkspace` でフォルダ表示
  - `ClockWindowController`：`date-monitor.tcl` 相当の最前面・枠なし・黒背景 `NSWindow`（A/B/ON/調整、`#ff5010` 円弧文字配置、調整時中心十字線、Esc 閉じ、500ms 更新、失敗時は PC 時刻フォールバック＋初回のみログ）
  - `BlackMaskWindowController`：`black-mask.tcl` 相当の最前面・枠なし・黒背景 `NSWindow`（5 秒周期監視・3 回連続失敗で自動クローズ、Esc / ダブルクリック閉じ）
- **フェーズ4シート / ウィンドウフック**: `Views/Panels/Phase4Sheets.swift`
  - `StandbyExitMenuSheet`（待機・終了メニュー）
  - `RemoteHostSelectionSheet`（`list_host.txt` 一覧・直接入力・Large GUI・編集・再読込・キャンセル）
  - `WindowCloseInterceptor`（メイン `NSWindowDelegate` プロキシによる Host 時閉じる確認）
- **コマンド生成・整形・読込**: `Services/StellariumCommands.swift`
- **日時 / メディア純粋ロジック**: `Services/DateMediaCommands.swift`
- **直列コマンドキュー・状態管理**: `ViewModels/AppViewModel.swift`
  - `.ssc` / `direct` 混在の直列キュー（`direct` 1 行制約、独自 `%` エンコードなし）
  - `pollMainStatusSilent()` によるサイレントポーリング（リクエスト合流付き）
- **Stellarium クライアント（ポート 8090）**: `Services/StellariumClient.swift`
- **ISC Info Server 互換サーバ（ポート 8091）**: `Services/ISCInfoServer.swift`
- **設定の永続化**: `Services/SettingsStore.swift`
  - 保存先: `~/Library/Application Support/Stellarium/isc-mac-native/settings.json`
  - 後方互換の `decodeIfPresent` でフェーズ4追加項目（`uiLanguage`、`schedulerEnabled`、`prepareOnStartup`、`manageStellariumProcess`、`stellariumExecutablePath`、`blackMaskSpec`）を読み書き

---

## 現在の到達範囲（フェーズ4時点）

- 全 8 タブ・全パネルの Selection 系コントロール結線、`objects_*.txt` / `list_fov-circular.txt` 読込、`selectioninfo` HTML 整形
- 日時 GUI（`DatePanelView`）：
  - 時刻/場所変化後の遅延カウンタ（`delayedComputeCounter == 2`）で `getSunPlanetsTime.ssc` / `getMoonTime.ssc` に続けてグリッド更新 `.ssc` 4 本（`updateEclipticDateLabels.ssc` / `updateSunDiurnalMotion.ssc` / `updateEarthOrbit.ssc` / `updateEarthOrbitLabels.ssc`）を直列実行
  - `list_start-time.txt` の `編集` ボタンを実結線
  - `Scheduling` 注記を内蔵常駐スケジューラ対応・既定 OFF の説明へ更新（稼働状態表示付き）
  - 待機メニュー表示中はポーリング周期 5 秒・`flagDo` 抑止
- Media GUI（`MediaPanelView`）：
  - `list_sky-image.txt` の `編集` ボタンを実結線
  - 表示中 Sky Image ID を `AppViewModel` で追跡し、終了・再起動時にも解除
- `GeneralPanelView`：Dome モードの方角切替（秒入力・`＜`/`＞`・`0`/`90`/`180`/`270`）、時計（`Off`/`A`/`B`/`ON`/`調整`）を実結線
- `ObjectsInfoPanelViews`：`list_fov-circular.txt` および `objects_*.txt` 6 件の `編集` ボタンを実結線
- `ConfigurationPanelView`：設定ファイル 5 件の編集・`フォルダを開く`、フェーズ4設定 UI（UI 言語・スケジューラ・起動時準備・プロセス管理・実行ファイルパス・黒マスク指定）、明示操作ボタン（`config.ini準備を実行` / `Stellarium起動` / `Stellarium終了` / `ウィンドウ最大化` / `ウィンドウ最小化` / `ウィンドウ復帰` / `黒マスク表示/非表示` / `ホスト追従`）を実結線。設定 OFF でも押下実行可
- `MainWindowView` / `ISCApp`：
  - `終` ボタン→待機・終了メニュー（開く際に `timerate=0` / `core.setMinFps(0.2)`、復帰時に元 MinFps へ戻す試行＋ログ）
  - Host 時のウィンドウ閉じる操作 / アプリ終了要求→非常用終了メニュー（キャンセルで閉じない）
  - Remote 起動時・切替時の接続先選択シート、`/new_remote_id` 取得、`FlagDomeMode` 追従（接続時・手動ボタン）
  - Dome モードの `--full-screen yes/no` 起動、モード切替時の `setFlagDomeMode.ssc` / `unsetFlagDomeMode.ssc` 送信、`blackMaskSpec` 指定時の起動時表示
  - `Options` 欄および設定タブの UI 言語切替（`ja`/`en`、`--lang` 連動）
  - `--kill` 引数（GUI を起動せず `stellarium` のみ終了して自身も終了）

---

## 安全側の既定と Tcl 版との差異

常駐ループ・プロセス管理・`config.ini` 書換は誤動作時に実機運用へ影響するため、Qt 版と同一の安全側既定（**既定 OFF**）としています。

| 項目 | Tcl 版 | Mac ネイティブ版（安全側既定・差異） |
| --- | --- | --- |
| 自動機能・管理機能の既定 | ランチャーで常駐・書換・起動管理を自動実行 | `schedulerEnabled=false`、`prepareOnStartup=false`、`manageStellariumProcess=false`（明示設定・引数・ボタン押下時のみ動作） |
| `config.ini` 追記方式 | 不足が 1 つでもあれば全項目を再追記 | 不足項目のみを末尾へ追記（既存行は書き換えず冪等）。書込前に `config.ini.isc-backup` へコピー（既存バックアップは上書きしない） |
| スケジューラのフラグ探索先と開始時処理 | Stellarium IO ディレクトリを参照、起動時に既存フラグを削除 | `infoServerRootPath` 直下を参照（既定は Stellarium IO ディレクトリで一致）。開始時に既存フラグを削除しない。**既存の `isc-scheduler` と併用する場合は本機能を OFF にすること** |
| 全終了メニュー / `--kill` | `stellarium`・`wish`・`tclsh` を停止 | `manageStellariumProcess` 有効時のみ `stellarium` を終了し、無効時は自アプリのみ終了。`--kill` も `stellarium` のみ対象（`wish`/`tclsh` は終了しない） |
| 時計（`date-monitor`） | 影描画・`source` 文読込あり、Stellarium 取得失敗時は即終了 | 影描画を省略し、`source` 行は読み込まず無視してログ記録。取得失敗時は PC 時刻へフォールバックし初回のみログ出力（即終了しない） |
| 黒マスク（`black-mask`） | 1 回の応答失敗で即終了 | 5 秒周期監視で **3 回連続失敗** したときに自動クローズ（誤検知抑止） |
| 編集ファイル不在時 | 内蔵エディタで新規作成 | `infoServerRootPath` 直下への作成可否をログに記録し、新規作成せず中止 |
| Remote 接続先選択キャンセル / ID 取得 | キャンセルや上限超過で即終了 | キャンセル時は従来設定で継続しログ。ID 取得失敗/上限時は ID なしで継続しログ。取得した ID は `getCurrentSettings_<id>.ssc`（ホスト追従）で使用 |
| Remote `FlagDomeMode` 追従 | 起動時取得 | 接続時および手動「ホスト追従」ボタン押下時のみ実行（常時監視はしない） |
| 日英 UI 切替辞書 | `transl.ja/en.tcl` 全件 | 主要ラベルの双方向辞書（`Phase4Commands`）。辞書未登録ラベルは日本語のまま維持 |

---

## テストターゲットについて

`Package.swift` にはテストターゲットを追加していません。既存ターゲットが `@main` を持つ `.executableTarget` のため、別テストターゲットから直接 `import` すると構成変更が必要になり、また現在の Linux 環境には `swiftc` が無くビルド・テスト実行の検証ができないため、既存ビルド構成を壊さない方針としています。

---

## 既知の制限・実機未検証・未実装

- **ビルド・実機未検証**: Linux 環境には `swiftc` が無いため、コンパイル・起動・Stellarium 実通信の検証は**未実施**です（macOS 実機または CI `macos-15` での確認が必要）。
- **実機未検証項目（フェーズ4機能）**:
  - `StellariumPreparer` による実 `config.ini` バックアップ・差分追記・`stellarium_version.isc.txt` 書出
  - `IscScheduler` の実 Stellarium への 250ms 周期フラグ連動送信
  - `ProcessControl` による Stellarium 起動・`pkill -x stellarium` 終了・`osascript` ウィンドウ制御（アクセシビリティ権限挙動を含む）
  - `BuiltinTextEditorWindowController` のダーク表示・`⌘S`・未保存クローズ確認、`TextEdit` 外部起動
  - `ClockWindowController` の `NSView.draw` 円弧文字配置・回転角・マルチモニタ座標・Esc 閉じ
  - `BlackMaskWindowController` の最前面維持・座標変換・3 回連続失敗自動クローズ・Esc/ダブルクリック閉じ
  - `WindowCloseInterceptor`（`NSWindowDelegate` プロキシ）と `ISCAppDelegate.applicationShouldTerminate` の実機確認
  - Remote モードの `/new_remote_id` 取得と `FlagDomeMode` 追従（実サーバ 8090/8091 連携）
  - `DatePanelView` からのグリッド更新 `.ssc` 4 本の実機発火確認
- **未実装項目**:
  - 動作モード/GUI サイズ選択ダイアログ（`.dlg_selmode`：起動引数 `--mode` または設定タブで切替）
  - 全初期化進捗ダイアログ（`send_ssc_to_initialize_all` 進捗表示）
  - NaN / 接続エラー / Remote ID 上限超過の専用再試行ダイアログ（現在はログ出力で代替）
  - `Options` の `仮名` チェックボックス
  - `Reload` ボタンからの GUI 入力値同期（現在は `main/status` の要約・`selectioninfo` 表示のみ）
  - `exec-args.txt` の読込互換
  - 辞書未登録ラベルの英語化（日本語のまま残ります）
- **URL 送信ガード**: 下部バーの `Doc` ボタンで表示された `http://` / `https://` URL は、誤送信防止のため **EXEC** 時に Stellarium へ送信せずログ案内のみ行います。
