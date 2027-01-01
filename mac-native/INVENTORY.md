# Interstellar Console Mac ネイティブ版 棚卸し表（INVENTORY）

> 本ドキュメントは `reference/` 配下の Tcl/Tk 版ソース（計18ファイル）を精査し、macOS ネイティブ版（SwiftUI / Swift 5.9+ / macOS 14+）の画面構成・機能・サービスへ対応付けた正本である。
> `reference/` は読み取り専用とし、既存の `.ssc` / `.inc` スクリプト仕様の変更は前提にしない。

凡例（対応状況）：

- **フェーズ1で対応**：本フェーズで実装済み（実通信・永続化・HTTP サーバ・UI 骨格を含む）
- **フェーズ1で対応（骨格）**：UI 配置または起動分岐・型定義のみ実装済み、実処理結線や詳細動作は次フェーズ以降
- **未対応（フェーズ2）**：Selection 系コントロールと主要 `.ssc` の結線
- **未対応（フェーズ3）**：`date-gui.tcl` / `media-gui.tcl` の同等実装
- **未対応（フェーズ4）**：`isc-scheduler.tcl` 相当、Remote モード詳細、Dome モード固有処理、プロセス管理・仕上げ

---

## 1. 参照 Tcl ソースファイル一覧（全18ファイル）

| Tcl ファイル | 行数 / 概要 | ネイティブ版の対応先 | 対応状況 |
| --- | --- | --- | --- |
| `misato-gui.tcl` | 6,581行 / 94 proc。メイン GUI（タブ・パネル・`.ssc` 呼出・ダイアログ） | `Views/MainWindowView.swift`, `Views/Panels/*`, `Services/StellariumClient.swift` | フェーズ1で対応（骨格）→ 詳細結線はフェーズ2/4 |
| `date-gui.tcl` | 2,177行 / 18 proc。日時表示・変更・惑星出入時刻・スケジューラ制御 | `Views/Panels/DatePanelView.swift`, `Services/DateMediaCommands.swift` | フェーズ3で対応（グリッド自動更新4本・常駐スケジューラ本体は未対応） |
| `media-gui.tcl` | 431行 / 8 proc。Sky Image 一覧の読込・表示/非表示・Solo・編集 | `Views/Panels/MediaPanelView.swift`, `Services/DateMediaCommands.swift` | フェーズ3で対応（`編集` はフェーズ4スタブ） |
| `iscserv.tcl` | 195行。HTTP 8091 サーバ（結果ファイル配信、`/`、`/new_remote_id`） | `Services/ISCInfoServer.swift` | フェーズ1で対応 |
| `exec_iscserv.tcl` | 23行。既存 `tclsh` 停止後に `iscserv.tcl 8091` を起動 | アプリ内組み込みサーバとして自動起動（独立プロセス不要） | フェーズ1で対応（設計統合） |
| `base-proc.tcl` | 344行。ファイル I/O、HTTP GET/POST、`selectioninfo` 取得・HTML 整形 | `Services/StellariumClient.swift`, `Services/SettingsStore.swift`（HTML 整形はフェーズ2） | フェーズ1で対応（HTTP 基盤） / 情報整形は未対応（フェーズ2） |
| `isc-proc.tcl` | 500行。スプラッシュ名、`isc_dialog`、内蔵テキストエディタ | SwiftUI シート/アラート/`TextEditor`（エディタ機能は後続フェーズ） | 未対応（フェーズ2〜3） |
| `local-config.tcl` | 468行。言語読込・フォント・色定義・スケーリング・ボタンラッパー | `Theme/ISCTheme.swift`, `Models/AppSettings.swift` | フェーズ1で対応（色・テーマ定義） / 多言語切替は未対応（フェーズ4） |
| `system-proc.tcl` | 284行。URL 定数、OS 判定、Stellarium パス/IO ディレクトリ、プロセス/ウィンドウ制御 | `Models/AppSettings.swift`, `Services/StellariumClient.swift`（プロセス制御はフェーズ4） | フェーズ1で対応（パス・URL） / 制御系は未対応（フェーズ4） |
| `exec_isc.tcl` | 338行。ランチャー（引数解析、`config.ini` 準備、サーバ/スケジューラ/Stellarium 起動） | `Models/LaunchMode.swift`（`LaunchOptions`）, `App/ISCApp.swift`（プロセス起動はフェーズ4） | フェーズ1で対応（引数骨格） / 起動管理は未対応（フェーズ4） |
| `isc-prepare.tcl` | 294行。`config.ini` 更新と `stellarium_version.isc.txt` 書き出し | サービス層へ移植予定（設定ファイル書込はフェーズ4） | 未対応（フェーズ4） |
| `isc-scheduler.tcl` | 115行。フラグファイル監視（0.25秒周期）と `.ssc` 自動実行 | バックグラウンドタスクへ移植予定 | 未対応（フェーズ4） |
| `date-monitor.tcl` | 761行。ドーム/FHD 向け時計オーバーレイ表示 | 専用オーバーレイ `NSWindow` として移植予定 | 未対応（フェーズ4） |
| `black-mask.tcl` | 141行。指定座標の黒マスク最前面ウィンドウ（Stellarium 監視付） | 専用 `NSWindow` として移植予定 | 未対応（フェーズ4） |
| `splash.tcl` | 113行。スプラッシュ表示（Ver.1.4 以降は `isc_dialog` へ統合され未使用） | macOS ネイティブ起動のため原則不要 | 未対応（廃止候補・フェーズ4で要否判断） |
| `create_star-labels_csv.tcl` | 90行。開発用 CSV 出力スクリプト（多言語天体名ダンプ） | アプリ本体対象外（開発用ユーティリティ） | 未対応（対象外） |
| `transl.ja.tcl` | 372行。日本語 UI 文字列辞書 | フェーズ1は日本語直書き、後続で String Catalog 化 | フェーズ1で対応（日本語ラベル） / 辞書化は未対応（フェーズ4） |
| `transl.en.tcl` | 372行 相当。英語 UI 文字列辞書 | String Catalog（`en` / `ja`）化予定 | 未対応（フェーズ4） |

---

## 2. 起動モード 4種とコマンドライン引数

Tcl 版ランチャー 4種（Navigator / Dome / GUI (Rescue) / Remote）をネイティブ版の `LaunchMode` およびコマンドライン引数 `--mode navi|dome|gui|remote` に対応付ける。

| 起動モード | Tcl 版の指定・挙動 | ネイティブ版指定 | タイトル/接続/UI の差異 | 対応状況 |
| --- | --- | --- | --- | --- |
| **Navigator** | `exec_isc.tcl -navi` → `misato-gui.tcl -host -navi -init` | `--mode navi` | Host 扱い。`flag_dome_mode = 0`。通常ウィンドウ起動。General の方角切替欄が `VIEW`（北/東/南/西/↑、初/−/+/←/→/↓）になる。GUI 欄に「終」ボタン表示。Normal GUI 既定 | フェーズ1で対応（モード切替・UI 切替・タイトル表示） / Stellarium 起動・初期化 `.ssc` は未対応（フェーズ4） |
| **Dome** | `exec_isc.tcl -dome` → `misato-gui.tcl -host -dome -init`（任意で `-no-fullscreen` / `-black-mask`） | `--mode dome` | Host 扱い。`flag_dome_mode = 1`。フルスクリーン起動対象。General の方角切替欄が「方角切替（秒, ＜/＞）＋ `0/90/180/270`」になる。GUI 欄に「終」ボタン表示。時計（`date-monitor`）や黒マスク対象。Large GUI 既定 | フェーズ1で対応（モード切替・UI 切替・タイトル表示） / フルスクリーン・`date-monitor`・`black-mask`・`setFlagDomeMode.ssc` は未対応（フェーズ4） |
| **GUI (Rescue)** | `exec_isc.tcl -gui-only -rescue` → `misato-gui.tcl -host - -rescue` | `--mode gui` | Host 扱い。Stellarium や `iscserv` の再起動を行わず既存 Stellarium に接続する救済起動。モード未確定時は起動後に Navi / Dome 選択（＋全終了ボタン）を表示 | フェーズ1で対応（モード切替・表示・既存接続前提・アプリ内モード切替） / 救済ダイアログと `exec_isc.tcl -kill` 相当は未対応（フェーズ4） |
| **Remote** | `misato-gui.tcl`（`-host` なし） | `--mode remote` | 非 Host 扱い。接続先選択ダイアログ（`list_host.txt` + 直接入力 `http://...:8090,8091`）を表示。ISC Info Server の `/new_remote_id` から ID（1〜9）を取得し、`getCurrentSettings_<id>.ssc` を使う。GUI 欄の「終」ボタン非表示、編集/フォルダを開くボタン非表示、Large GUI 既定。ホスト側の `FlagDomeMode` に追従 | フェーズ1で対応（モード切替・接続先設定 UI・`終` ボタン非表示・タイトル表示・8091 `/new_remote_id` サーバ互換） / クライアント側 ID 取得・`list_host.txt` 読込・ホストモード自動追従・Remote 制限は未対応（フェーズ4） |

### 補助ランチャー引数（`exec_isc.tcl` / `exec-args.txt`）

| 引数 | Tcl 版での役割 | ネイティブ版方針 | 対応状況 |
| --- | --- | --- | --- |
| `-kill` | Stellarium・ISC 全プロセス停止 | 終了メニュー / `--kill` 相当を検討 | 未対応（フェーズ4） |
| `-no-fullscreen` | Dome モードでフルスクリーン無効化＋最大化 | `--no-fullscreen` オプションとして検討 | 未対応（フェーズ4） |
| `-black-mask w,h,x,y` | 黒マスク最前面ウィンドウ表示 | `--black-mask` として検討 | 未対応（フェーズ4） |
| `-lang ja\|en` / `isc-lang.txt` | UI 言語切替 | macOS 言語設定またはアプリ内設定へ統合 | 未対応（フェーズ4） |
| `exec-args.txt` | 追加起動引数のファイル指定 | `AppSettings` 永続化へ統合（必要なら読込互換） | 未対応（フェーズ4） |

---

## 3. UI テーマ・配色実測値（`local-config.tcl` / `misato-gui.tcl`）

| 用途 | Tcl 版のカラー値 | ネイティブ版 `ISCTheme` | 対応状況 |
| --- | --- | --- | --- |
| ウィンドウ/パネル背景 | `#000000` | `ISCTheme.background` (`#000000`) | フェーズ1で対応 |
| 通常ラベル文字 | `#ff5050` | `ISCTheme.labelForeground` (`#ff5050`) | フェーズ1で対応 |
| 通常ボタン背景 / 文字 | `#383838` / `#ff6060` | `ISCTheme.buttonBackground` / `buttonForeground` | フェーズ1で対応 |
| 選択中タブ背景 / 文字 | `#d08000` / `#000000` | `ISCTheme.selectedTabBackground` / `selectedTabForeground` | フェーズ1で対応 |
| 終了（`終`）ボタン背景 / 文字 | `#701010` / `#ff9090` | `ISCTheme.exitButtonBackground` / `exitButtonForeground` | フェーズ1で対応 |
| `Reload` ボタン背景 | `#203060` | `ISCTheme.reloadButtonBackground` | フェーズ1で対応 |
| サブ見出し（新ブロック）背景 / 文字 | `#501010` / `#ff7070` | `ISCTheme.sectionBannerBackground` / `sectionBannerForeground` | フェーズ1で対応 |
| 反転ラベル背景 / 文字 | `#d05050` / `#000000` | `ISCTheme.invertedLabelBackground` / `invertedLabelForeground` | フェーズ1で対応 |
| 入力欄背景 / 文字 / キャレット | `#303030` / `#ffe000` / `#00ff00` | `ISCTheme.entryBackground` / `entryForeground` | フェーズ1で対応 |
| テキスト領域文字 | `#ff7030` | `ISCTheme.textForeground` | フェーズ1で対応 |
| チェックボックス選択色 | `#e0a000` | `ISCTheme.checkboxSelected` | フェーズ1で対応 |
| フォーカス枠 | `#9a3030` | `ISCTheme.focusBorder` | フェーズ1で対応 |
| グループ枠（labelframe） | 枠線 2px + タイトル文字列 | `ISCLabelFrame` コンポーネント | フェーズ1で対応 |
| Normal / Large GUI サイズ切替 | `SZ10`〜`SZ12` / `SZ14`〜`SZ20` | `AppSettings.useLargeGUI`（フォントサイズ切替基盤） | フェーズ1で対応（骨格） |

---

## 4. `misato-gui.tcl` 画面要素・機能棚卸し

### 4.1 上部バー（`.fr_guitab`）

#### `.lf_gui`（`GUI` labelframe）

| 要素 / ボタン | Tcl 変数・コールバック | 呼び出す `.ssc` / API | ネイティブ版配置 | 対応状況 |
| --- | --- | --- | --- | --- |
| `終`（Host のみ表示） | `exit_or_reboot` | `core.setMinFps(0.2)`, `getCurrentMinFps.ssc`, 待機メニュー（全終了/Navi-Dome切替/GUI再起動/Screen最小化/GUI最小化/戻る） | 上部左 `GUI` フレーム内（`remote` 時は非表示） | フェーズ1で対応（配置・モード連動表示切替） / 待機メニュー実処理は未対応（フェーズ4） |
| `日時` | `open_date_gui .date_gui` | `date-gui.tcl` ウィンドウを開く | 上部左 `GUI` フレーム内（`DatePanelView` シート表示） | フェーズ3で対応 |
| `Media` | `open_media_gui .media_gui 0` | `media-gui.tcl` ウィンドウを開く | 上部左 `GUI` フレーム内（`MediaPanelView` シート表示） | フェーズ3で対応 |
| `Reload` | `reload_all_gui_params` | `getCurrentSettings_*.ssc` / `getCurrentMinFps.ssc` / `main/status` | 上部左 `GUI` フレーム内 | フェーズ1で対応（`GET /api/main/status` 実行へ結線） / 設定値同期は未対応（フェーズ2） |

#### `.lf_selection`（`Selection` タブボタン列）

| タブ ID | 表示名 | Tcl 切替 proc | 表示する labelframe 構成 | ネイティブ版 `SelectionTab` | 対応状況 |
| --- | --- | --- | --- | --- | --- |
| `.b_tab0` | `一般` | `select_general` | `General`, `Constellation`, `Solar System`, `Grid Lines` | `.general` | フェーズ1で対応（タブ切替・選択色 `#d08000`） |
| `.b_tab1` | `星座 春` | `select_spring` | `General`, `Constellation`, `Spring Constel.`, `Spring Asterism/Stars` | `.spring` | フェーズ1で対応（タブ切替・選択色 `#d08000`） |
| `.b_tab2` | `星座 夏` | `select_summer` | `General`, `Constellation`, `Summer Constel.`, `Summer Asterism/Stars` | `.summer` | フェーズ1で対応（タブ切替・選択色 `#d08000`） |
| `.b_tab3` | `星座 秋` | `select_autumn` | `General`, `Constellation`, `Autumn Constel.`, `Autumn Asterism/Stars` | `.autumn` | フェーズ1で対応（タブ切替・選択色 `#d08000`） |
| `.b_tab4` | `星座 冬` | `select_winter` | `General`, `Constellation`, `Winter Constel.`, `Winter Asterism/Stars` | `.winter` | フェーズ1で対応（タブ切替・選択色 `#d08000`） |
| `.b_tab5` | `天体` | `select_dso` | `General`, `Objects`, `Objects 1`, `Objects 2` | `.objects` | フェーズ1で対応（タブ切替・選択色 `#d08000`） |
| `.b_tab6` | `情報` | `select_objinfo` | `Objects`, `Object Info` | `.info` | フェーズ1で対応（タブ切替・選択色 `#d08000`） |
| `.b_tab7` | `設定` | `select_config` | `General`, `Solar System`, `Grid Lines`, `Configuration` | `.config` | フェーズ1で対応（タブ切替・選択色 `#d08000`） |

### 4.2 `.lf_general`（`General` パネル）

| 行 / グループ | コントロール | 主な `.ssc` / Stellarium API | ネイティブ版配置 | 対応状況 |
| --- | --- | --- | --- | --- |
| 初期設定 | `全`, `VIEW`, `場所`, `20時` | `localInitSettings.ssc`, `localInitView.ssc`, `localInitLocation.ssc`, `setFlagDomeMode.ssc` / `unsetFlagDomeMode.ssc`, `core.setDate` | `GeneralPanelView` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 時刻レート（日周運動） | `０`, `実`, 入力欄, `＜`, `＞`（±20） | `core.setTimeRate(...)` | `GeneralPanelView` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 太陽系・光害 | `ON`, `Off`, `太陽系OFF` | `setLightPollution.ssc`, `unsetLightPollution.ssc`, `setLandscape.ssc`, `unsetSolarSystemLightPollution.ssc` | `GeneralPanelView` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 大気 | `FOG`, `ON`, `Off` | `LandscapeMgr.setFlagAtmosphere`, `setFlagFog` | `GeneralPanelView` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 天の川 光量 | `初期値`, 入力欄, `＜`, `＞`（±0.1） | `MilkyWay.setIntensity(...)` | `GeneralPanelView` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 星表現（絶対 / 相対） | 各 `初期値`, 入力欄, `＜`, `＞`（±0.05） | `StelSkyDrawer.setAbsoluteStarScale` / `setRelativeStarScale` | `GeneralPanelView` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 流星群名 | `Off`, `ON` | `MeteorShowers.setEnableMarker` | `GeneralPanelView` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 流星 ZHR | `0`, 入力欄, `<`, `>`（±1000） | `SporadicMeteorMgr.setZHR` | `GeneralPanelView` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 方角 | `ON`, `Off` | `setCardinal.ssc` / `setCardinalWithRuby.ssc`, `unsetCardinal.ssc` | `GeneralPanelView` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 風景（透） | `初`, 入力欄, `ON`, `Off` | `LandscapeMgr.setLandscapeTransparency`, `setFlagLandscape` | `GeneralPanelView` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 視点（Navi 時） | `北/東/南/西/↑`, `初期値/−/+/←/→/↓` | `StelMovementMgr.moveToAltAzi`, `zoomTo`, `localInitView.ssc` | `GeneralPanelView`（`mode != .dome`） | フェーズ1で対応（配置・モード切替） / 結線は未対応（フェーズ2） |
| 方角切替（Dome 時） | 入力欄（秒）, `＜/＞`, `0/90/180/270` | `core.moveToAltAzi(..., azchange_duration)` | `GeneralPanelView`（`mode == .dome`） | フェーズ1で対応（配置・モード切替） / 結線は未対応（フェーズ4） |
| 場所 | 惑星 Combobox, 高 `初`+入力欄+`m`, 緯度 `初`+入力欄+`Ｓ/Ｎ`, 経度 `初`+入力欄+`Ｗ/Ｅ` | `core.setObserverLocation(...)` | `GeneralPanelView` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 最小FPS | `初`, 入力欄, `＜`, `＞`（±1.0） | `core.setMinFps(...)` | `GeneralPanelView` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 時計 | `Off`, `A`, `B`, `ON`, `調整` | `date-monitor.tcl` 起動/停止（PID 管理） | `GeneralPanelView` | フェーズ1で対応（配置骨格） / 実装は未対応（フェーズ4） |

### 4.3 `.lf_constel`（`Constellation` パネル）

| 項目 | コントロール | 主な `.ssc` / Stellarium API | 対応状況 |
| --- | --- | --- | --- |
| 初期値 | `初期値`（`reset_constellation`） | 星座関連状態を一括初期化 | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 星座名称 | `ON`, `Off` | `ConstellationMgr.setFlagLabels` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 星座線 | `ON`, `Off` | `ConstellationMgr.setFlagLines` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 星座絵 | `Off`, `1`, `2`, `3`, `4`, `5` | `ConstellationMgr.setFlagArt`, `setArtIntensity(0.1〜0.5)` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 星座境界線 | `ON`, `Off` | `ConstellationMgr.setFlagBoundaries` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| アステリズム名称 | `Off`, `ON` | `AsterismMgr.setFlagLabels` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| アステリズム | `Off`, `全` | `AsterismMgr.setFlagIsolateAsterismSelected`, `deselectAsterisms`, `setFlagLines` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 星座 選択 | `全88`, `黄12`, `Unset` | `setConstellationAll.ssc`, `setEclipticConstellationAll.ssc`, `unsetConstellationAll.ssc` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 黄道帯 | `Off`, `ON` | `ConstellationMgr.setFlagZodiac` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 恒星 名称 | `Off`, 入力欄, `＜`, `＞`（±0.1） | `StarMgr.setLabelsAmount` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |

### 4.4 季節別星座・アステリズム・一等星パネル

#### 春（`lf_spring` / `lf_spring_asterism_star`）
- 星座（13座）：おおぐま座, こぐま座, しし座, うしかい座, おとめ座, からす座, かに座, かみのけ座, りょうけん座, うみへび座, コップ座, ケンタウルス座, みなみじゅうじ座
- アステリズム（7種）：北斗七星, 北斗七星5倍線, 春の大三角, 春の大曲線, 春のDiamond, 乙女座のＬ, カシオペヤ座5倍線
- 恒星個別ラベル（9星＋`全Off`/`全ON`）：北極星, ミザール, アークトゥルス, スピカ, レグルス, デネボラ, コル・カロリ, リギル・ケンタウルス, アクルックス
- 対応状況：**フェーズ1で対応（配置骨格・全ボタン一覧表示） / `.ssc`・`direct` 結線は未対応（フェーズ2）**

#### 夏（`lf_summer` / `lf_summer_asterism_star`）
- 星座（13座）：はくちょう座, こと座, わし座, さそり座, いて座, てんびん座, ヘルクレス座, かんむり座, へびつかい座, へび座, りゅう座, いるか座, おおかみ座
- アステリズム（7種）：北斗七星, 北斗七星5倍線, 夏の大三角, 北十字, ティーポット, 南斗六星, カシオペヤ座5倍線
- 恒星個別ラベル（6星＋`全Off`/`全ON`）：北極星, アンタレス, ベガ, アルタイル, デネブ, アルビレオ
- 対応状況：**フェーズ1で対応（配置骨格・全ボタン一覧表示） / 結線は未対応（フェーズ2）**

#### 秋（`lf_autumn` / `lf_autumn_asterism_star`）
- 星座（13座）：カシオペヤ座, ペガスス座, アンドロメダ座, ペルセウス座, ケフェウス座, うお座, くじら座, みなみのうお座, みずがめ座, おひつじ座, やぎ座, つる座, ちょうこくしつ座
- アステリズム（6種）：北斗七星, 北斗七星5倍線, 秋の四辺形, 四辺形から北極星, メドゥーサの首, カシオペヤ座5倍線
- 恒星個別ラベル（5星＋`全Off`/`全ON`）：北極星, ミラ, フォーマルハウト, デネブ・カイトス, アルフェラッツ
- 対応状況：**フェーズ1で対応（配置骨格・全ボタン一覧表示） / 結線は未対応（フェーズ2）**

#### 冬（`lf_winter` / `lf_winter_asterism_star`）
- 星座（14座）：オリオン座, おおいぬ座, こいぬ座, ふたご座, おうし座, ぎょしゃ座, うさぎ座, はと座, いっかくじゅう座, きりん座, やまねこ座, とも座, りゅうこつ座, アルゴ船座
- アステリズム（5種）：北斗七星, 北斗七星5倍線, 冬の大三角, 冬のダイヤモンド, カシオペヤ座5倍線
- 恒星個別ラベル（11星＋`全Off`/`全ON`）：北極星, すばる, ベテルギウス, リゲル, シリウス, プロキオン, ポルックス, カストル, カペラ, アルデバラン, カノープス
- 対応状況：**フェーズ1で対応（配置骨格・全ボタン一覧表示） / 結線は未対応（フェーズ2）**

### 4.5 `.lf_solarsystem`（`Solar System` パネル）

| 項目 | コントロール | 主な `.ssc` / Stellarium API | 対応状況 |
| --- | --- | --- | --- |
| 初期値 | `初期値`（`reset_solarsystem`） | 太陽系関連設定を初期化 | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 太陽系 表示 | `Off`, `ON` | `unsetSolarSystem.ssc`, `setSolarSystem.ssc`, `updateLightMoonPollution.ssc` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 太陽系 天体名称 | `Unset`, 入力欄, `＜`, `＞`（±0.5） | `SolarSystem.setLabelsAmount` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 軌道（v25 以降 / 未満で分岐） | v25未満：`Unset`, `全`, `惑`, `水/金/火/木/土/天/海`, `月` / v25以降：`Unset`, `SET`, `色`, `月` | `initPlanetaryOrbits.ssc`, `set*Orbit.ssc`, `setPlanetaryOrbits.ssc`, `setMoonPlanetaryOrbits.ssc`, `SolarSystem.setOrbitColorStyle` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 地球 軌道 | `Unset`, `SET`, `DATE` | `unsetEarthOrbitLabels.ssc`, `unsetEarthOrbit.ssc`, `setEarthOrbit.ssc`, `setEarthOrbitLabels.ssc` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 天体 表示サイズ | 惑星 `惑1x`/`400x`/入力/`＜`/`＞`、月 `月1x`/`初`/入力/`＜`/`＞`、太陽 `太1x`/`初`/入力/`＜`/`＞` | `localInitMoonScale.ssc`, `localInitSunScale.ssc`, `setMoonScale1x.ssc`, `setSunScale1x.ssc`, `SolarSystem.set*Scale` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 名称個別（10天体） | `全Off`, `全ON`, 太陽/月/水星/金星/地球/火星/木星/土星/天王星/海王星 各 `ON`/`Off` | `update_star_labels` / `update_star_labels_by_group`（`createStarLabels.ssc` + `_tmp_starLabels.isc.txt`） | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |

### 4.6 `.lf_dso_p0` / `p1` / `p2`（`Objects`, `Objects 1`, `Objects 2` パネル）

| パネル / 項目 | コントロール | 主な `.ssc` / データファイル / API | 対応状況 |
| --- | --- | --- | --- |
| `Objects`：星雲/星団 一覧 | 位置表示 `ON`/`Off`、カタログ選択 `NGC`/`IC`/`M`、ヒント `0`/入力/`＜`/`＞`、ラベル `0`/入力/`＜`/`＞` | `NebulaMgr.setFlagHints`, `setFlagShow`, `setCatalogFilters`, `setHintsAmount`, `setLabelsAmount` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| `Objects`：天体 個別 | 星雲/星団写真表示 `Off`/`ON`、リセット `マーカー`/`VIEW`、天体選択 入力欄+`SET` | `setDSOImages.ssc`, `unsetDSOImages.ssc`, `core.setSelectedObjectMarkerVisible`, `reset_dso_zoom_on_server`, `core.selectObjectByName` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| `Objects`：移動&ズーム(度) | `32`, `16`, `8`, `4`, `2`, `1`, `0.3`, `0.1`, `0.03`, `0.01` | `moveZoomToSelectedFov*.ssc`（全10種） | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| `Objects`：視野円(度) | `編集`, `Off`, 入力欄, `ON` | `list_fov-circular.txt`, `SpecialMarkersMgr.setFlagFOVCircularMarker` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| `Objects 1` | 春（編集ボタン＋天体ボタン群）、夏、etc.1 | `objects_spring.txt`, `objects_summer.txt`, `objects_etc1.txt` | フェーズ1で対応（配置骨格） / ファイル読込・結線は未対応（フェーズ2） |
| `Objects 2` | 秋、冬、etc.2 | `objects_autumn.txt`, `objects_winter.txt`, `objects_etc2.txt` | フェーズ1で対応（配置骨格） / ファイル読込・結線は未対応（フェーズ2） |

### 4.7 `.lf_gridlines`（`Grid Lines` パネル）

| 項目 | コントロール | 主な `.ssc` / Stellarium API | 対応状況 |
| --- | --- | --- | --- |
| 初期値 | `初期値`（`reset_gridlines`） | 座標線状態を一括初期化 | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 座標線 表示 | `ON`, `Off` | `setFlagGridLines.ssc`, `unsetFlagGridLines.ssc` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 高度方位 | `SET`, `Unset` | `GridLinesMgr.setFlagAzimuthalGrid` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 黄経/黄緯 | `SET`, `Unset` | `GridLinesMgr.setFlagEclipticGrid` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 黄道 | `DATE`, `SET`, `Unset` | `setEclipticDateLabels.ssc`, `unsetEclipticDateLabels.ssc`, `GridLinesMgr.setFlagEclipticLine` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 赤経/赤緯 | `SET`, `Unset` | `GridLinesMgr.setFlagEquatorGrid` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 天の赤道 | `SET`, `Unset` | `GridLinesMgr.setFlagEquatorLine` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 太陽 日周運動 | `SET`, `Unset` | `setSunDiurnalMotion.ssc`, `unsetSunDiurnalMotion.ssc` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 銀経/銀緯 | `SET`, `Unset` | `GridLinesMgr.setFlagGalacticGrid` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 銀河面 | `SET`, `Unset` | `GridLinesMgr.setFlagGalacticEquatorLine` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |

### 4.8 `.lf_objinfo`（`Object Info` パネル）

| 項目 | コントロール | 主な API | 対応状況 |
| --- | --- | --- | --- |
| 天体情報テキスト | スクロール付き読取専用テキスト | `GET /api/main/status` の `selectioninfo`（HTML → プレーンテキスト整形） | フェーズ1で対応（生 JSON / ステータス文字列表示骨格） / HTML 整形は未対応（フェーズ2） |
| `Reload` | ボタン | `get_object_data_from_stellarium_and_set` | フェーズ1で対応（`GET /api/main/status` 実行へ結線） / HTML 整形表示は未対応（フェーズ2） |
| `クリップボードへコピー` | ボタン | `NSPasteboard` へコピー | フェーズ1で対応（実装済み） |

### 4.9 `.lf_config`（`Configuration` パネル）

| 項目 | コントロール | 主な `.ssc` / API / ファイル | 対応状況 |
| --- | --- | --- | --- |
| GUI & Info of Screen | `Off`, `GUI`, `INFO1`, `2`, `3` | `StelMovementMgr.setFlagEnableMouse*`, `core.setSelectedObjectMarkerVisible`, `setGuiVisible`, `setSelectedObjectInfo` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| Display Gamma | `初`, 入力欄, `≪/<` / `>/≫`（±0.1, ±0.01） | `core.setDisplayGamma` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| Projection Mode | Combobox（10〜11種、v25+ で `ProjectionMollweide` 追加） | `core.setProjectionMode` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| Disk Viewport | `初期値`, `Off`, `ON` | `core.setDiskViewport` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| View FOV | `初`, 入力欄, `≪/<` / `>/≫`（±5.0, ±0.5） | `StelMovementMgr.zoomTo` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| Viewport X / Y | 各 `初`, 入力欄, `≪/<` / `>/≫`（±0.1, ±0.01） | `core.moveViewport` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| View Altitude | `初`, 入力欄, `≪/<` / `>/≫`（±5.0, ±0.5） | `core.moveToAltAzi` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| View Azimuth | `初`, 入力欄, `≪/<` / `>/≫`（±10.0, ±1.0） | `core.moveToAltAzi` | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| 設定ファイル編集 | `localConfig.ssc`, `localInitView.ssc`, `localInitLocation.ssc`, `localInitSettings.ssc`, `date-monitor_conf.txt`, `フォルダを開く` | テキストエディタ / Finder 起動 | フェーズ1で対応（配置骨格） / 起動結線は未対応（フェーズ4） |
| （ネイティブ固有）接続設定・モード | Stellarium URL, ISC Info Server ポート/ルートディレクトリ, 起動モード, Large GUI, 保存ボタン | `SettingsStore`（JSON 永続化） | フェーズ1で対応 |

### 4.10 下部バー（`.lf_codefield` / `.lf_options`）

| パネル | コントロール | 主な動作 / API | 対応状況 |
| --- | --- | --- | --- |
| `Log / Send or Exec an SSC` | `Clr`, `Date`, `Doc`, 入力欄（ログ兼送信欄）, `EXEC` | `.ssc` で終わる場合は `POST /api/scripts/run`、それ以外は `POST /api/scripts/direct`（`~`→空白、`'`→`"` 変換はネイティブでは生送信または互換変換） | フェーズ1で対応（`Clr` / `Date` / `Doc` / `EXEC` 結線済み、`main/status` 疎通テストも利用可） |
| `Options` | `Lang` Combobox（`ja_JP`, `KANA`, `en_US`, `fr_FR`, `es_ES`, `it_IT`, `pt_PT`, `de_DE`, `ru_RU`, `zh_TW`） | `core.setAppLanguage`（v0 系は `仮名` チェックボックス） | フェーズ1で対応（配置骨格） / 結線は未対応（フェーズ2） |
| `Options` | `仮名` チェックボックス（major_ver <= 0 時） | `update_gui_label_supported_ruby` | 未対応（フェーズ4：Stellarium 25+ 主体なら不要か要確認） |
| `Options` | `外部Editor` チェックボックス | `flag_external_editor` | フェーズ1で対応（永続化設定へ保持骨格） / 外部エディタ起動は未対応（フェーズ4） |

### 4.11 ダイアログ・サブ機能（`misato-gui.tcl` / `isc-proc.tcl`）

| ダイアログ / 機能 | 概要 | 対応状況 |
| --- | --- | --- |
| リモート接続先選択（`.dlg_remote`） | `list_host.txt` 読込、直接入力（`http://<host>:8090,8091`）、Large GUI 選択、編集、キャンセル | 未対応（フェーズ4：フェーズ1は設定パネルと `--mode remote` で URL 指定可能） |
| 動作モード/GUIサイズ選択（`.dlg_selmode`） | Navigation / Dome /（Rescue 時）全終了、Large GUI チェック | 未対応（フェーズ4） |
| Standby / Exit メニュー（`.dlg_stdby_mode`） | 省電力待機（MinFps=0.2）、全終了、Navi/Dome 切替、GUI 再起動、Screen 最小化、GUI 最小化、戻る | 未対応（フェーズ4） |
| 非常用終了メニュー（`urgent_exit_or_reboot`） | メインウィンドウ閉じるボタン押下時のメニュー | 未対応（フェーズ4） |
| 全初期化進捗ダイアログ | `send_ssc_to_initialize_all` の 5段階進捗表示 | 未対応（フェーズ2〜4） |
| 接続エラー/上限超過/NaN 再試行ダイアログ | `iscserv` / Stellarium 未接続、Remote ID 上限、Alt/Az NaN 再試行 | 未対応（フェーズ4：フェーズ1はログ欄へエラー表示） |
| 内蔵テキストエディタ（`open_isc_text_editor`） | 保存確認、変更フラグ、Ctrl+S | 未対応（フェーズ3〜4） |

---

## 5. `date-gui.tcl` 棚卸し（全パネル）

| labelframe / ブロック | 要素・機能 | 使用 `.ssc` / データファイル | 対応状況 |
| --- | --- | --- | --- |
| `Date Time Info`（`.lf_dateinfo`） | スクリーン日時、場所（惑星/経度/緯度/標高）、スクリーンUTC、太陽（出/没）、天文薄明（始/終）、月（月齢/出/没） | `_tmp_SunPlanetsTime.isc.txt`, `_tmp_MoonTime.isc.txt`, `getMoonTime.ssc`, `getSunPlanetsTime.ssc`, `_tmp_count_*.isc.txt`, `GET /api/main/status` | フェーズ3で対応（グリッド自動更新 `.ssc` 4本は正本不在のため未結線） |
| `Set Date Time`（`.lf_setdate`） | `即送信` チェック、`SEND`、`取消`、年4桁/月2桁/日2桁/時2桁/分2桁/秒2桁の各 `+`/`-` ボタン群 | `core.setDate`（Host+光害制御ON時は 250ms 後 `updateLightMoonPollution.ssc`） | フェーズ3で対応 |
| `Planets Rise/Transit/Set`（`.lf_planetsinfo0`/`1`, `.lf00_planetsinfo`） | コンパクト表示（`詳`・金/木/土）と詳細表示（水/金/火/木/土/天/海の出/南中/没、`コンパクト表示`） | `_tmp_SunPlanetsTime.isc.txt`, `_tmp_count_sunplanets_info.isc.txt` | フェーズ3で対応 |
| `PC Info`（`.lf_pcinfo`） | PC 日付時刻表示、日付 `SET`、時刻 `SET` | `core.setDate` | フェーズ3で対応 |
| `Scheduling / Automatic Parameter Adjustment`（`.lf_scheduling`） | `薄明・月明・光害を制御`、`朝薄明で太陽系ON` チェックボックス（Host のみ表示） | `flag_light_moon_pollution`, `flag_astronomical_dawn` ファイル（`isc-scheduler` 連動） | フェーズ3で対応（フラグファイル作成/削除のみ。常駐監視ループはフェーズ4） |
| `List of User's Time`（`.lf_timelst`） | `編集`（フェーズ4スタブ）、`本日日付も送信` チェック、時刻プリセットボタン群（3列） | `list_start-time.txt`（ローカル探索経路） | フェーズ3で対応（`編集` はフェーズ4） |

---

## 6. `media-gui.tcl` 棚卸し（全パネル）

| labelframe / ブロック | 要素・機能 | 使用 API / ファイル | 対応状況 |
| --- | --- | --- | --- |
| `Sky Image`（`.lf_sky_image`） | `画像選択` ラベル、`1つだけ表示`（Solo）チェック、`全Off`、`再読込`、`編集`（Host 時・フェーズ4スタブ）、画像チェックリスト（名前＋パス/座標/サイズ表示） | `GET http://<host>:<infoServerPort>/list_sky-image.txt`, `core.loadSkyImage(...)`, `core.removeSkyImage(...)` | フェーズ3で対応（`編集` はフェーズ4） |
| Host 時初期化 | `<infoServerRootPath>/media/list_sky-image.txt` が存在すれば IO ディレクトリ直下へコピー | `<infoServerRootPath>/list_sky-image.txt` | フェーズ3で対応 |
| 下部ログ・操作欄（`.fr_bottom`） | `Log` テキスト欄、`フォルダを開く`（Host 時） | Finder 起動（`NSWorkspace`） | フェーズ3で対応 |
| クローズ時解除 | 表示中の Sky Image を全て `core.removeSkyImage` で解除 | `destroy_media_gui` 準拠 | フェーズ3で対応 |

---

## 7. バックグラウンドサービス・周辺機能

| サービス / 機能 | Tcl 版の仕様 | ネイティブ版設計 | 対応状況 |
| --- | --- | --- | --- |
| **Stellarium HTTP クライアント（8090）** | `POST /api/scripts/run` (`id=<dir>/<file>.ssc`), `POST /api/scripts/direct` (`code=<1行>`), `GET /api/main/status` | `StellariumClient`（`URLSession` + `async/await`、form-urlencoded 対応、生 JSON + 構造化デコード） | フェーズ1で対応 |
| **ISC Info Server（8091）** | `GET /` → `ok\r\n`, `GET /new_remote_id` → `isc_remote/1..9` 排他割当（IP 単位）, `GET /<path>` → IO ディレクトリ内ファイル配信（binary/LF 変換）, 非 GET → `501` | `ISCInfoServer`（`Network.framework` `NWListener` / `NWConnection`、起動時 `isc_remote/1..9` 掃除、`..` トラバーサル防御付き） | フェーズ1で対応 |
| **設定永続化** | `initialSettings.isc.txt`、`localConfig.ssc`、`list_host.txt` 等に分散 | `SettingsStore`（`~/Library/Application Support/Stellarium/isc-mac-native/settings.json` へ保存し既存配置と衝突しない） | フェーズ1で対応 |
| **`isc-prepare` 相当** | `config.ini` の `[plugins_load_at_startup]`, `[RemoteControl]`, `[localization]`, `[color]` 確認・追記、`stellarium_version.isc.txt` 書出 | `StellariumPreparer`（フェーズ4実装予定） | 未対応（フェーズ4） |
| **`isc-scheduler` 相当** | `flag_light_moon_pollution` / `flag_astronomical_dawn` 監視（0.25秒周期）→ `updateLightMoonPollution.ssc` / `setSolarSystem.ssc` 実行 | `ISCScheduler`（Swift Task ループ、フェーズ4実装予定） | 未対応（フェーズ4） |
| **Stellarium 起動・終了・ウィンドウ制御** | `/Applications/Stellarium.app/Contents/MacOS/stellarium` の起動/停止、`osascript` による最大化/非表示/復帰 | `Process` + AppKit / AppleScript（フェーズ4実装予定） | 未対応（フェーズ4） |
| **`date-monitor` / `black-mask`** | ドーム向け時計表示、黒マスクウィンドウ | 専用 `NSWindow`（フェーズ4実装予定） | 未対応（フェーズ4） |

---

## 8. 既存 `.ssc` / データファイル参照一覧（変更なし前提）

`reference/` 内の全 Tcl ファイルから参照される `.ssc`（実在スクリプト名、サンプル `foo.ssc` を除く64種）はそのまま共有利用する。

- **初期設定・環境**：`localConfig.ssc`, `localInitLocation.ssc`, `localInitMoonScale.ssc`, `localInitSettings.ssc`, `localInitSunScale.ssc`, `localInitView.ssc`, `setFlagDomeMode.ssc`, `unsetFlagDomeMode.ssc`
- **状態取得**：`getCurrentMinFps.ssc`, `getCurrentSettings.ssc`, `getCurrentSettings_0.ssc`（＋ Remote 用 `getCurrentSettings_1.ssc`〜`9.ssc`）, `getMoonTime.ssc`, `getSunPlanetsTime.ssc`, `remote_id.ssc`
- **ラベル・方角・光害**：`createStarLabels.ssc`, `setCardinal.ssc`, `setCardinalWithRuby.ssc`, `unsetCardinal.ssc`, `updateCardinal.ssc`, `setLightPollution.ssc`, `unsetLightPollution.ssc`, `updateLightMoonPollution.ssc`, `setLandscape.ssc`
- **星座・太陽系・軌道**：`setConstellationAll.ssc`, `setEclipticConstellationAll.ssc`, `unsetConstellationAll.ssc`, `setSolarSystem.ssc`, `unsetSolarSystem.ssc`, `unsetSolarSystemLightPollution.ssc`, `initPlanetaryOrbits.ssc`, `setMercuryOrbit.ssc`, `setVenusOrbit.ssc`, `setEarthOrbit.ssc`, `unsetEarthOrbit.ssc`, `setEarthOrbitLabels.ssc`, `unsetEarthOrbitLabels.ssc`, `updateEarthOrbit.ssc`, `updateEarthOrbitLabels.ssc`, `setMarsOrbit.ssc`, `setJupiterOrbit.ssc`, `setSaturnOrbit.ssc`, `setUranusOrbit.ssc`, `setNeptuneOrbit.ssc`, `setMoonsOrbits.ssc`, `setPlanetaryOrbits.ssc`, `setMoonPlanetaryOrbits.ssc`, `setMoonScale1x.ssc`, `setSunScale1x.ssc`
- **座標線・日周運動・DSO**：`setFlagGridLines.ssc`, `unsetFlagGridLines.ssc`, `setEclipticDateLabels.ssc`, `unsetEclipticDateLabels.ssc`, `updateEclipticDateLabels.ssc`, `setSunDiurnalMotion.ssc`, `unsetSunDiurnalMotion.ssc`, `updateSunDiurnalMotion.ssc`, `setDSOImages.ssc`, `unsetDSOImages.ssc`
- **DSO ズーム（10種）**：`moveZoomToSelectedFov32.ssc`, `moveZoomToSelectedFov16.ssc`, `moveZoomToSelectedFov8.ssc`, `moveZoomToSelectedFov4.ssc`, `moveZoomToSelectedFov2.ssc`, `moveZoomToSelectedFov1.ssc`, `moveZoomToSelectedFov0.3.ssc`, `moveZoomToSelectedFov0.1.ssc`, `moveZoomToSelectedFov0.03.ssc`, `moveZoomToSelectedFov0.01.ssc`

### 8091 サーバ経由・ローカル参照データファイル

- 結果・状態：`stellarium_version.isc.txt`, `initialSettings.isc.txt`, `_tmp_currentSettings_0.isc.txt`（および `_1`〜`_9`）, `_tmp_currentMinFps.isc.txt`, `_tmp_starLabels.isc.txt`, `_tmp_SunMoonTime.isc.txt`, `_tmp_MoonTime.isc.txt`, `_tmp_SunPlanetsTime.isc.txt`, `_tmp_count_moon_info.isc.txt`, `_tmp_count_sunplanets_info.isc.txt`, `remote_id.isc.txt`
- PID / フラグ：`_tmp_date-monitor_pid.isc.txt`, `_tmp_isc-scheduler_pid.isc.txt`, `flag_light_moon_pollution`, `flag_astronomical_dawn`, `isc_remote/1`〜`9`
- ユーザ設定リスト：`list_host.txt`, `list_sky-image.txt`, `list_fov-circular.txt`, `list_start-time.txt`, `objects_spring.txt`, `objects_summer.txt`, `objects_autumn.txt`, `objects_winter.txt`, `objects_etc1.txt`, `objects_etc2.txt`, `date-monitor_conf.txt`, `exec-args.txt`, `isc-lang.txt`

---

## 9. 未決事項・互換性上の注意点

1. **`POST /api/scripts/direct` の文字エスケープ**：Tcl 版は `base-proc.tcl` で `Content-Type` を付けずに生ボディ `code=...` を送っている。ネイティブ版では `Content-Type: application/x-www-form-urlencoded; charset=utf-8` とパーセントエンコードを付与する（`+` や `&` や日本語を含む式の破損防止）。実機 Stellarium（v24/v25 以降）での挙動をフェーズ2までに検証する。
2. **`iscserv.tcl` の `/new_remote_id` 実装詳細**：IPv6 環境で IPv4-mapped アドレス（`::ffff:192.168.x.x`）が来た場合は IPv4 文字列へ正規化して比較する。また、Tcl 版では `isc_remote/` のファイル解放（タイムアウト/切断）を持たないため、既存の再起動時リセット互換を維持しつつ、将来の Kindle ISC Remote 運用でスロット枯渇が問題になる場合は管理 UI からの手動リセットを検討する（プロトコル互換性は維持）。
3. **パストラバーサル防御**：`iscserv.tcl` は `$server_root$fname` を直接連結しているが、ネイティブ版 `ISCInfoServer` では `standardizedFileURL` を用いて `serverRoot` 外へのアクセスを `404 Not Found` で拒否する。通常の `.ssc` 結果ファイルや `list_sky-image.txt` 配信には影響しない。
4. **`localConfig.ssc` からの `stellarium_script_dir` 取得**：Tcl 版はカレントディレクトリの `localConfig.ssc` を読み取るが、Mac ネイティブ版（`.app` / SwiftPM 実行）はカレントディレクトリが不定になり得る。フェーズ1は設定値（既定 `interstellar-console`）として保持し、フェーズ2/4 で `localConfig.ssc` 自動検出をどこから読むか決定する。
5. **設定ファイル保存先**：`SPEC.md` に従い `~/Library/Application Support/Stellarium/isc-mac-native/settings.json` に保存する。既存の `config.ini` / `initialSettings.isc.txt` とは衝突しない。
6. **Stellarium バージョン取得と分岐**：`stellarium_version.isc.txt` が存在しない状態でアプリ単体起動した場合、フェーズ1はエラー終了させず UI を表示する（Tcl 版は即 `exit`）。フェーズ4で `isc-prepare` 相当と起動シーケンスを統合する際に、単体接続モード（GUI Rescue）の扱いを最終決定する。
7. **`direct` の複数行禁止制約**：`misato-gui.tcl` コメント記載の通り、Stellarium の `/api/scripts/direct` へ制御構文や複数行を送るとクラッシュする恐れがある。ネイティブ版の `Code / Log` 送信欄でも1行ずつ送信する制御・注意喚起を徹底する。
8. **Mac での `osascript` アクセシビリティ権限**：`control_stellarium_window` 相当（フェーズ4）で System Events を使う場合、macOS のアクセシビリティ権限が必要になる。
9. **`.ssc` / `.inc` の変更提案（記録のみ・未実装）**：現時点で仕様変更が必要な箇所はない。将来、`iscserv.tcl` 以外の手段（Stellarium 側からの HTTP 結果返却等）を検討する場合は互換性を維持しつつ別提案とする。

---

## 10. フェーズ別対応サマリー

| フェーズ | 主な到達目標 |
| --- | --- |
| **フェーズ1（完了）** | `INVENTORY.md` 正本作成、SwiftPM 骨格、ダークテーマと全8タブ・全パネル配置、`StellariumClient`（8090：`scripts/run`, `scripts/direct`, `main/status`）、`ISCInfoServer`（8091：`/`、`/new_remote_id`、ファイル配信）、設定 JSON 永続化、`--mode navi\|dome\|gui\|remote` 切替、`README.md` |
| **フェーズ2（完了）** | `General` / `Constellation` / 季節別4種 / `Solar System` / `Objects` / `Grid Lines` / `Configuration` / `Object Info` の全コントロールを `.ssc` / `direct` へ結線、`objects_*.txt` 読込、HTML 整形 |
| **フェーズ3（完了）** | `date-gui.tcl`（日時変更、太陽/月/惑星時刻、PC 時刻、スケジューラフラグファイル管理、ユーザ時刻リスト）、`media-gui.tcl`（`list_sky-image.txt` 読込・Sky Image 表示/Solo/全Off/フォルダを開く）同等実装 |
| **フェーズ4** | `isc-prepare` / `isc-scheduler` / `date-monitor` / `black-mask` / Stellarium 起動終了制御、Remote 接続先選択ダイアログ・ID 取得・追従、Dome モード詳細、日英切替、仕上げ |
