# Interstellar Console Qt 6 版 棚卸し表（INVENTORY）

> 本ドキュメントはルートの `INVENTORY.md`（Tcl/Tk 版 18 ファイルの棚卸し正本）を、Qt 6 Widgets 版（C++17 / CMake、`native-qt/`）へ対応付け直したものである。
> `reference/` は読み取り専用とし、既存の `.ssc` / `.inc` スクリプト仕様の変更は前提にしない。

凡例（対応状況）：

- **フェーズ1で対応**：本フェーズで実装済み（実通信・永続化・HTTP サーバ・UI 動作を含む）
- **フェーズ1で対応（骨格）**：UI 配置または起動分岐・型定義のみ実装済み（未結線ボタンは押下時に「未結線（フェーズ2）: ...」をログ出力）
- **未対応（フェーズ2）**：Selection 系コントロールと主要 `.ssc` の結線
- **未対応（フェーズ3）**：`date-gui.tcl` / `media-gui.tcl` の同等実装
- **フェーズ4で対応**：`Phase4Commands` / `Phase4Services` および各パネル結線で実装済み（実機未検証項目は `README.md` 参照）
- **未実装**：`.dlg_selmode`、全初期化進捗ダイアログ、NaN 再試行ダイアログ、`仮名` チェック、`Reload` 値同期、`exec-args.txt` 読込互換

---

## 1. 参照 Tcl ソースファイル一覧（全18ファイル）

| Tcl ファイル | 行数 / 概要 | Qt 版の対応先 | 対応状況 |
| --- | --- | --- | --- |
| `misato-gui.tcl` | 6,581行 / 94 proc。メイン GUI（タブ・パネル・`.ssc` 呼出・ダイアログ） | `src/ui/MainWindow.*`, `src/ui/*Panel.*`, `src/network/StellariumClient.*`, `src/ui/Phase4Services.*` | フェーズ1〜4で対応（`.dlg_selmode` / 全初期化進捗 / NaN 再試行ダイアログ / `Reload` 値同期は未実装） |
| `date-gui.tcl` | 2,177行 / 18 proc。日時表示・変更・惑星出入時刻・スケジューラ制御 | `src/ui/DatePanel.*`, `src/core/DateMediaCommands.*` | フェーズ3〜4で対応（グリッド更新 4 本・`編集` ボタン結線済み） |
| `media-gui.tcl` | 431行 / 8 proc。Sky Image 一覧の読込・表示/非表示・Solo・編集 | `src/ui/MediaPanel.*`, `src/core/DateMediaCommands.*` | フェーズ3〜4で対応（`編集` ボタン結線済み） |
| `iscserv.tcl` | 195行。HTTP 8091 サーバ（結果ファイル配信、`/`、`/new_remote_id`） | `src/server/IscInfoServer.*` | フェーズ1で対応 |
| `exec_iscserv.tcl` | 23行。既存 `tclsh` 停止後に `iscserv.tcl 8091` を起動 | アプリ内組み込みサーバとして自動起動（host モード時） | フェーズ1で対応（設計統合） |
| `base-proc.tcl` | 344行。ファイル I/O、HTTP GET/POST、`selectioninfo` 取得・HTML 整形 | `src/network/StellariumClient.*`, `src/core/AppSettings.*`, `src/core/StellariumCommands.*` | フェーズ1〜2で対応 |
| `isc-proc.tcl` | 500行。スプラッシュ名、`isc_dialog`、内蔵テキストエディタ | `src/ui/Phase4Services.*`（`BuiltinTextEditorDialog`, `EditorService`） | フェーズ4で対応（内蔵エディタ・保存確認・Ctrl+S） |
| `local-config.tcl` | 468行。言語読込・フォント・色定義・スケーリング・ボタンラッパー | `src/ui/Theme.*`, `src/ui/PanelHelpers.*`, `src/core/AppSettings.*`, `src/core/Phase4Commands.*` | フェーズ1〜4で対応（主要ラベル日英切替） |
| `system-proc.tcl` | 284行。URL 定数、OS 判定、Stellarium パス/IO ディレクトリ、プロセス/ウィンドウ制御 | `src/core/Phase4Commands.*`, `src/ui/Phase4Services.*`（`ProcessControl`） | フェーズ4で対応（安全側既定 OFF、実機未検証） |
| `exec_isc.tcl` | 338行。ランチャー（引数解析、`config.ini` 準備、サーバ/スケジューラ/Stellarium 起動） | `src/core/LaunchMode.*`, `src/main.cpp` | フェーズ4で対応（`exec-args.txt` 未実装、安全側既定 OFF） |
| `isc-prepare.tcl` | 294行。`config.ini` 更新と `stellarium_version.isc.txt` 書き出し | `src/core/Phase4Commands.*`, `src/ui/Phase4Services.*`（`StellariumPreparer`） | フェーズ4で対応（差分追記・冪等・バックアップ付き） |
| `isc-scheduler.tcl` | 115行。フラグファイル監視（0.25秒周期）と `.ssc` 自動実行 | `src/ui/Phase4Services.*`（`IscScheduler`） | フェーズ4で対応（既定 OFF・`settings.ioDirectory` 参照・開始時既存フラグ非削除） |
| `date-monitor.tcl` | 761行。ドーム/FHD 向け時計オーバーレイ表示 | `src/ui/Phase4Services.*`（`ClockOverlayWidget`, `ClockWindowController`） | フェーズ4で対応（影省略・`source` 無視・PC 時刻フォールバック、実機未検証） |
| `black-mask.tcl` | 141行。指定座標の黒マスク最前面ウィンドウ（Stellarium 監視付） | `src/ui/Phase4Services.*`（`BlackMaskWindow`） | フェーズ4で対応（3 回連続失敗クローズ、実機未検証） |
| `splash.tcl` | 113行。スプラッシュ表示（Ver.1.4 以降は `isc_dialog` へ統合され未使用） | 原則不要 | 対象外（廃止） |
| `create_star-labels_csv.tcl` | 90行。開発用 CSV 出力スクリプト（多言語天体名ダンプ） | アプリ本体対象外 | 対象外 |
| `transl.ja.tcl` | 372行。日本語 UI 文字列辞書 | `src/core/Phase4Commands.*`（双方向辞書） | フェーズ4で対応（主要ラベル） |
| `transl.en.tcl` | 372行 相当。英語 UI 文字列辞書 | `src/core/Phase4Commands.*`（双方向辞書） | フェーズ4で対応（主要ラベル、辞書外は日本語維持） |

---

## 2. 起動モード 4種とコマンドライン引数

| 起動モード | Tcl 版の指定・挙動 | Qt 版指定 | タイトル/接続/UI の差異 | 対応状況 |
| --- | --- | --- | --- | --- |
| **Navigator** | `exec_isc.tcl -navi` → `misato-gui.tcl -host -navi -init` | `--mode navi` | Host 扱い。`General` が `VIEW` 表示。`終` ボタン表示。Info Server 自動起動 | フェーズ1で対応（モード切替・UI 切替・タイトル・Info Server） / Stellarium 起動はフェーズ4で対応（プロセス管理有効時のみ。初期化 `.ssc` は従来経路） |
| **Dome** | `exec_isc.tcl -dome` → `misato-gui.tcl -host -dome -init`（任意で `-no-fullscreen` / `-black-mask`） | `--mode dome` | Host 扱い。`General` が `方角切替（秒, ＜/＞, 0/90/180/270）` 表示。`終` ボタン表示。Info Server 自動起動 | フェーズ1で対応（モード切替・UI 切替・タイトル・Info Server） / フルスクリーン・`date-monitor`・`black-mask` はフェーズ4で対応（安全側既定OFF、実機未検証） |
| **GUI (Rescue)** | `exec_isc.tcl -gui-only -rescue` → `misato-gui.tcl -host - -rescue` | `--mode gui` | 既定モード。Host 扱い。`終` ボタン表示。Info Server 自動起動 | フェーズ1で対応（モード切替・タイトル・Info Server） / `--kill` はフェーズ4で対応。救済ダイアログ（`.dlg_selmode`）は未実装（`--mode`/設定タブで代替） |
| **Remote** | `misato-gui.tcl`（`-host` なし） | `--mode remote` | 非 Host 扱い。Info Server を起動しない。`終` ボタン非表示 | フェーズ1で対応（モード切替・`終` ボタン非表示・Info Server 抑止・設定画面の接続先変更） / クライアント側 `/new_remote_id` 取得・`list_host.txt`・ホスト追従はフェーズ4で対応（実機未検証） |

### 補助ランチャー引数（`exec_isc.tcl` / `exec-args.txt`）

| 引数 | Tcl 版での役割 | Qt 版方針 | 対応状況 |
| --- | --- | --- | --- |
| `-kill` | Stellarium・ISC 全プロセス停止 | `--kill`（`stellarium` のみ終了、`wish`/`tclsh` は対象外） | フェーズ4で対応 |
| `-no-fullscreen` | Dome モードでフルスクリーン無効化＋最大化 | `--no-fullscreen`（最大化試行） | フェーズ4で対応 |
| `-black-mask w,h,x,y` | 黒マスク最前面ウィンドウ表示 | `--black-mask w,h,x,y` | フェーズ4で対応 |
| `-lang ja\|en` / `isc-lang.txt` | UI 言語切替 | `--lang ja\|en` および `QSettings`（`uiLanguage`） | フェーズ4で対応 |
| `exec-args.txt` | 追加起動引数のファイル指定 | `QSettings` 永続化へ統合（ファイル互換読込は未実装） | 未実装 |
| （Qt 版追加） | — | `--enable-scheduler` / `--prepare` / `--manage-stellarium` | フェーズ4で対応 |

---

## 3. UI テーマ・配色実測値（`local-config.tcl` / `misato-gui.tcl`）

| 用途 | Tcl 版のカラー値 | Qt 版 `src/ui/Theme.cpp` | 対応状況 |
| --- | --- | --- | --- |
| ウィンドウ/パネル背景 | `#000000` | `QWidget` / `QMainWindow` 背景 `#000000` | フェーズ1で対応 |
| 通常ラベル文字 | `#ff5050` | `QLabel` `#ff5050` | フェーズ1で対応 |
| 通常ボタン背景 / 文字 | `#383838` / `#ff6060` | `QPushButton` `#383838` / `#ff6060` | フェーズ1で対応 |
| 選択中タブ背景 / 文字 | `#d08000` / `#000000` | `QPushButton[tabSelected="true"]` `#d08000` / `#000000` | フェーズ1で対応 |
| 終了（`終`）ボタン背景 / 文字 | `#701010` / `#ff9090` | `QPushButton#exitButton` `#701010` / `#ff9090` | フェーズ1で対応 |
| `Reload` ボタン背景 | `#203060` | `QPushButton[role="reload"]` `#203060` | フェーズ1で対応 |
| サブ見出し（新ブロック）背景 / 文字 | `#501010` / `#ff7070` | `QLabel[role="sectionHeader"]` `#501010` / `#ff7070` | フェーズ1で対応 |
| 入力欄背景 / 文字 | `#303030` / `#ffe000` | `QLineEdit`, `QComboBox`, `QSpinBox` `#303030` / `#ffe000` | フェーズ1で対応 |
| テキスト領域文字 | `#ff7030` | `QPlainTextEdit` `#080808` / `#ff7030` | フェーズ1で対応 |
| チェックボックス選択色 | `#e0a000` | `QCheckBox::indicator:checked` `#e0a000` | フェーズ1で対応 |
| フォーカス枠 | `#9a3030` | `:focus` / `:hover` 枠 `#9a3030` | フェーズ1で対応 |
| グループ枠（labelframe） | 枠線 2px + タイトル文字列 | `QGroupBox`（枠線 2px） | フェーズ1で対応 |
| Normal / Large GUI サイズ切替 | `SZ10`〜`SZ12` / `SZ14`〜`SZ20` | `AppSettingsData::largeGui`（QSS フォント切替） | フェーズ1で対応 |

---

## 4. `misato-gui.tcl` 画面要素・機能棚卸し

### 4.1 上部バー（`.fr_guitab`）

#### `.lf_gui`（`GUI` labelframe）

| 要素 / ボタン | Tcl 変数・コールバック | 呼び出す `.ssc` / API | Qt 版配置 | 対応状況 |
| --- | --- | --- | --- | --- |
| `終`（Host のみ表示） | `exit_or_reboot` | 待機・終了メニュー | 上部左 `GUI` フレーム（`remote` 時非表示） | フェーズ1で対応（表示切替） / 待機・終了メニューはフェーズ4で対応 |
| `日時` | `open_date_gui .date_gui` | `date-gui.tcl` | 上部左 `GUI` フレーム（`DatePanel` 起動） | フェーズ3で対応 |
| `Media` | `open_media_gui .media_gui 0` | `media-gui.tcl` | 上部左 `GUI` フレーム（`MediaPanel` 起動） | フェーズ3で対応 |
| `Reload` | `reload_all_gui_params` | `GET /api/main/status` | 上部左 `GUI` フレーム | フェーズ1で対応（`main/status` 取得・要約表示） / 設定値同期は未対応（フェーズ2） |

#### `.lf_selection`（`Selection` タブボタン列）

| タブ ID | 表示名 | Tcl 切替 proc | 表示するパネル構成 | Qt 版 `SelectionTab` | 対応状況 |
| --- | --- | --- | --- | --- | --- |
| `.b_tab0` | `一般` | `select_general` | `General`, `Constellation`, `Solar System`, `Grid Lines` | `General` | フェーズ1で対応 |
| `.b_tab1` | `星座 春` | `select_spring` | `General`, `Constellation`, `Spring Constel.`, `Spring Asterism/Stars` | `Spring` | フェーズ1で対応 |
| `.b_tab2` | `星座 夏` | `select_summer` | `General`, `Constellation`, `Summer Constel.`, `Summer Asterism/Stars` | `Summer` | フェーズ1で対応 |
| `.b_tab3` | `星座 秋` | `select_autumn` | `General`, `Constellation`, `Autumn Constel.`, `Autumn Asterism/Stars` | `Autumn` | フェーズ1で対応 |
| `.b_tab4` | `星座 冬` | `select_winter` | `General`, `Constellation`, `Winter Constel.`, `Winter Asterism/Stars` | `Winter` | フェーズ1で対応 |
| `.b_tab5` | `天体` | `select_dso` | `General`, `Objects`, `Objects 1`, `Objects 2` | `Objects` | フェーズ1で対応 |
| `.b_tab6` | `情報` | `select_objinfo` | `Objects`, `Object Info` | `Info` | フェーズ1で対応 |
| `.b_tab7` | `設定` | `select_config` | `General`, `Solar System`, `Grid Lines`, `Configuration` | `Config` | フェーズ1で対応 |

### 4.2 `.lf_general`（`General` パネル：`src/ui/GeneralPanel.*`）

| 行 / グループ | コントロール | 主な `.ssc` / Stellarium API | 対応状況 |
| --- | --- | --- | --- |
| 初期設定 | `全`, `VIEW`, `場所`, `20時` | `localInitSettings.ssc`, `localInitView.ssc`, `localInitLocation.ssc`, `core.setDate` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 時刻レート（日周運動） | `０`, `実`, 入力欄, `＜`, `＞` | `core.setTimeRate(...)` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 太陽系・光害 | `ON`, `Off`, `太陽系OFF` | `setLightPollution.ssc`, `unsetLightPollution.ssc`, `unsetSolarSystemLightPollution.ssc` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 大気 | `FOG`, `ON`, `Off` | `LandscapeMgr.setFlagAtmosphere`, `setFlagFog` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 天の川 光量 | `初期値`, 入力欄, `＜`, `＞` | `MilkyWay.setIntensity(...)` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 星表現（絶対 / 相対） | 各 `初期値`, 入力欄, `＜`, `＞` | `StelSkyDrawer.setAbsoluteStarScale` / `setRelativeStarScale` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 流星群名 | `Off`, `ON` | `MeteorShowers.setEnableMarker` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 流星 ZHR | `0`, 入力欄, `<`, `>` | `SporadicMeteorMgr.setZHR` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 方角 | `ON`, `Off` | `setCardinal.ssc`, `unsetCardinal.ssc` | **フェーズ1で対応（実結線）** |
| 風景（透） | `初`, 入力欄, `ON`, `Off` | `LandscapeMgr.setLandscapeTransparency`, `setFlagLandscape` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 視点（Navi 時） | `北/東/南/西/↑`, `初期値/−/+/←/→/↓` | `StelMovementMgr.moveToAltAzi`, `zoomTo`, `localInitView.ssc` | フェーズ1で対応（配置・モード切替） / 結線は未対応（フェーズ2） |
| 方角切替（Dome 時） | 入力欄（秒）, `＜/＞`, `0/90/180/270` | `core.moveToAltAzi(..., azchange_duration)` | フェーズ1で対応（配置・モード切替） / フェーズ4で結線済み |
| 場所 | 惑星 Combobox, 高 `初`+入力+`m`, 緯度 `初`+入力+`Ｓ/Ｎ`, 経度 `初`+入力+`Ｗ/Ｅ` | `core.setObserverLocation(...)` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 最小FPS | `初`, 入力欄, `＜`, `＞` | `core.setMinFps(...)` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 時計 | `Off`, `A`, `B`, `ON`, `調整` | `date-monitor.tcl` 起動/停止 | フェーズ1で対応（骨格） / フェーズ4で対応（実機未検証） |

### 4.3 `.lf_constel`（`Constellation` パネル：`src/ui/ConstellationPanel.*`）

| 項目 | コントロール | 主な `.ssc` / Stellarium API | 対応状況 |
| --- | --- | --- | --- |
| 初期値 | `初期値` | 星座関連状態を一括初期化 | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 星座名称 | `ON`, `Off` | `ConstellationMgr.setFlagLabels(true/false)` | **フェーズ1で対応（実結線）** |
| 星座線 | `ON`, `Off` | `ConstellationMgr.setFlagLines(true/false)` | **フェーズ1で対応（実結線）** |
| 星座絵 | `Off`, `1`, `2`, `3`, `4`, `5` | `ConstellationMgr.setFlagArt`, `setArtIntensity(0.1〜0.5)` | **フェーズ1で対応（実結線）** |
| 星座境界線 | `ON`, `Off` | `ConstellationMgr.setFlagBoundaries` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| アステリズム名称 | `Off`, `ON` | `AsterismMgr.setFlagLabels` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| アステリズム | `Off`, `全` | `AsterismMgr.setFlagIsolateAsterismSelected`, `setFlagLines` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 星座 選択 | `全88`, `黄12`, `Unset` | `setConstellationAll.ssc`, `setEclipticConstellationAll.ssc`, `unsetConstellationAll.ssc` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 黄道帯 | `Off`, `ON` | `ConstellationMgr.setFlagZodiac` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 恒星 名称 | `Off`, 入力欄, `＜`, `＞` | `StarMgr.setLabelsAmount` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |

### 4.4 季節別星座・アステリズム・恒星パネル（`src/ui/SeasonalPanels.*`）

#### 春（`Spring Constel.` / `Spring Asterism/Stars`）
- 星座（13座）：おおぐま座, こぐま座, しし座, うしかい座, おとめ座, からす座, かに座, かみのけ座, りょうけん座, うみへび座, コップ座, ケンタウルス座, みなみじゅうじ座
- アステリズム（7種）：北斗七星, 北斗七星5倍線, 春の大三角, 春の大曲線, 春のDiamond, 乙女座のＬ, カシオペヤ座5倍線
- 恒星個別ラベル（9星＋`全Off`/`全ON`）：北極星, ミザール, アークトゥルス, スピカ, レグルス, デネボラ, コル・カロリ, リギル・ケンタウルス, アクルックス
- 対応状況：**フェーズ1で対応（骨格：全ボタン配置済み） / `.ssc`・`direct` 結線は未対応（フェーズ2）**

#### 夏（`Summer Constel.` / `Summer Asterism/Stars`）
- 星座（13座）：はくちょう座, こと座, わし座, さそり座, いて座, てんびん座, ヘルクレス座, かんむり座, へびつかい座, へび座, りゅう座, いるか座, おおかみ座
- アステリズム（7種）：北斗七星, 北斗七星5倍線, 夏の大三角, 北十字, ティーポット, 南斗六星, カシオペヤ座5倍線
- 恒星個別ラベル（6星＋`全Off`/`全ON`）：北極星, アンタレス, ベガ, アルタイル, デネブ, アルビレオ
- 対応状況：**フェーズ1で対応（骨格：全ボタン配置済み） / 結線は未対応（フェーズ2）**

#### 秋（`Autumn Constel.` / `Autumn Asterism/Stars`）
- 星座（13座）：カシオペヤ座, ペガスス座, アンドロメダ座, ペルセウス座, ケフェウス座, うお座, くじら座, みなみのうお座, みずがめ座, おひつじ座, やぎ座, つる座, ちょうこくしつ座
- アステリズム（6種）：北斗七星, 北斗七星5倍線, 秋の四辺形, 四辺形から北極星, メドゥーサの首, カシオペヤ座5倍線
- 恒星個別ラベル（5星＋`全Off`/`全ON`）：北極星, ミラ, フォーマルハウト, デネブ・カイトス, アルフェラッツ
- 対応状況：**フェーズ1で対応（骨格：全ボタン配置済み） / 結線は未対応（フェーズ2）**

#### 冬（`Winter Constel.` / `Winter Asterism/Stars`）
- 星座（14座）：オリオン座, おおいぬ座, こいぬ座, ふたご座, おうし座, ぎょしゃ座, うさぎ座, はと座, いっかくじゅう座, きりん座, やまねこ座, とも座, りゅうこつ座, アルゴ船座
- アステリズム（5種）：北斗七星, 北斗七星5倍線, 冬の大三角, 冬のダイヤモンド, カシオペヤ座5倍線
- 恒星個別ラベル（11星＋`全Off`/`全ON`）：北極星, すばる, ベテルギウス, リゲル, シリウス, プロキオン, ポルックス, カストル, カペラ, アルデバラン, カノープス
- 対応状況：**フェーズ1で対応（骨格：全ボタン配置済み） / 結線は未対応（フェーズ2）**

### 4.5 `.lf_solarsystem`（`Solar System` パネル：`src/ui/SolarSystemPanel.*`）

| 項目 | コントロール | 主な `.ssc` / Stellarium API | 対応状況 |
| --- | --- | --- | --- |
| 初期値 | `初期値` | 太陽系関連設定を初期化 | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 太陽系 表示 | `Off`, `ON` | `unsetSolarSystem.ssc`, `setSolarSystem.ssc` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 太陽系 天体名称 | `Unset`, 入力欄, `＜`, `＞` | `SolarSystem.setLabelsAmount` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 軌道 | `Unset`, `全`, `惑`, `水/金/火/木/土/天/海`, `SET`, `色`, `月` | `initPlanetaryOrbits.ssc`, `set*Orbit.ssc`, `setOrbitColorStyle` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 地球 軌道 | `Unset`, `SET`, `DATE` | `unsetEarthOrbit*.ssc`, `setEarthOrbit*.ssc` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 天体 表示サイズ | 惑星 `惑1x`/`400x`/入力/`＜`/`＞`、月 `月1x`/`初`/入力/`＜`/`＞`、太陽 `太1x`/`初`/入力/`＜`/`＞` | `localInit*Scale.ssc`, `set*Scale1x.ssc`, `SolarSystem.set*Scale` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 名称個別（10天体） | `全Off`, `全ON`, 太陽/月/水星/金星/地球/火星/木星/土星/天王星/海王星 各 `Off`/`ON` | `createStarLabels.ssc` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |

### 4.6 `.lf_dso_p0` / `p1` / `p2`（`src/ui/ObjectsPanels.*`）

| パネル / 項目 | コントロール | 主な `.ssc` / データファイル / API | 対応状況 |
| --- | --- | --- | --- |
| `Objects`：星雲/星団 一覧 | 位置表示 `Off`/`ON`、カタログ選択 `NGC`/`IC`/`M`、ヒント `0`/入力/`＜`/`＞`、ラベル `0`/入力/`＜`/`＞` | `NebulaMgr.*` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| `Objects`：天体 個別 | 星雲/星団写真表示 `Off`/`ON`、リセット `マーカー`/`VIEW`、天体選択 入力+`SET` | `setDSOImages.ssc`, `unsetDSOImages.ssc`, `core.selectObjectByName` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| `Objects`：移動&ズーム(度) | `32`, `16`, `8`, `4`, `2`, `1`, `0.3`, `0.1`, `0.03`, `0.01` | `moveZoomToSelectedFov*.ssc`（全10種） | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| `Objects`：視野円(度) | `編集`, `Off`, 入力欄, `ON` | `list_fov-circular.txt`, `SpecialMarkersMgr.setFlagFOVCircularMarker` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| `Objects 1` | 春（`編集`＋案内）, 夏（`編集`＋案内）, etc.1（`編集`＋案内） | `objects_spring.txt`, `objects_summer.txt`, `objects_etc1.txt` | フェーズ1で対応（骨格） / ファイル読込・結線は未対応（フェーズ2） |
| `Objects 2` | 秋（`編集`＋案内）, 冬（`編集`＋案内）, etc.2（`編集`＋案内） | `objects_autumn.txt`, `objects_winter.txt`, `objects_etc2.txt` | フェーズ1で対応（骨格） / ファイル読込・結線は未対応（フェーズ2） |

### 4.7 `.lf_gridlines`（`Grid Lines` パネル：`src/ui/GridLinesPanel.*`）

| 項目 | コントロール | 主な `.ssc` / Stellarium API | 対応状況 |
| --- | --- | --- | --- |
| 初期値 | `初期値` | 座標線状態を一括初期化 | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 座標線 表示 | `ON`, `Off` | `setFlagGridLines.ssc`, `unsetFlagGridLines.ssc` | **フェーズ1で対応（実結線）** |
| 高度方位 | `SET`, `Unset` | `GridLinesMgr.setFlagAzimuthalGrid` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 黄経/黄緯 | `SET`, `Unset` | `GridLinesMgr.setFlagEclipticGrid` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 黄道 | `DATE`, `SET`, `Unset` | `setEclipticDateLabels.ssc`, `GridLinesMgr.setFlagEclipticLine` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 赤経/赤緯 | `SET`, `Unset` | `GridLinesMgr.setFlagEquatorGrid` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 天の赤道 | `SET`, `Unset` | `GridLinesMgr.setFlagEquatorLine` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 太陽 日周運動 | `SET`, `Unset` | `setSunDiurnalMotion.ssc`, `unsetSunDiurnalMotion.ssc` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 銀経/銀緯 | `SET`, `Unset` | `GridLinesMgr.setFlagGalacticGrid` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 銀河面 | `SET`, `Unset` | `GridLinesMgr.setFlagGalacticEquatorLine` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |

### 4.8 `.lf_objinfo`（`Object Info` パネル：`src/ui/ObjectInfoPanel.*`）

| 項目 | コントロール | 主な API | 対応状況 |
| --- | --- | --- | --- |
| 天体情報テキスト | 読み取り専用 `QPlainTextEdit` | `GET /api/main/status` の日時・場所・`selectioninfo`（簡易タグ除去） | フェーズ1で対応（簡易整形） / 詳細整形は未対応（フェーズ2） |
| `Reload` | ボタン | `GET /api/main/status` | **フェーズ1で対応（実結線）** |
| `クリップボードへコピー` | ボタン | `QClipboard` へコピー | **フェーズ1で対応（実結線）** |

### 4.9 `.lf_config`（`Configuration` パネル：`src/ui/ConfigPanel.*`）

| 項目 | コントロール | 主な `.ssc` / API / ファイル | 対応状況 |
| --- | --- | --- | --- |
| GUI & Info of Screen | `Off`, `GUI`, `INFO1`, `2`, `3` | `setGuiVisible`, `setSelectedObjectInfo` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| Display Gamma | `初`, 入力欄, `≪/<` / `>/≫` | `core.setDisplayGamma` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| Projection Mode | `QComboBox`（11種） | `core.setProjectionMode` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| Disk Viewport | `初期値`, `Off`, `ON` | `core.setDiskViewport` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| View FOV | `初`, 入力欄, `≪/<` / `>/≫` | `StelMovementMgr.zoomTo` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| Viewport X / Y | 各 `初`, 入力欄, `≪/<` / `>/≫` | `core.moveViewport` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| View Altitude / View Azimuth | 各 `初`, 入力欄, `≪/<` / `>/≫` | `core.moveToAltAzi` | フェーズ1で対応（骨格） / 結線は未対応（フェーズ2） |
| 設定ファイル編集 | `localConfig.ssc`, `localInitView.ssc`, `localInitLocation.ssc`, `localInitSettings.ssc`, `date-monitor_conf.txt`, `フォルダを開く` | エディタ / ファイルマネージャ起動 | フェーズ1で対応（骨格） / 起動フェーズ4で結線済み |
| （Qt 版固有）接続・表示設定 | Host, Port, Script Dir, Info Server Port, IO Directory, 起動モード, Large GUI, `設定を保存・適用` | `AppSettingsStore`（`QSettings` 永続化） | **フェーズ1で対応** |

### 4.10 下部バー（`.lf_codefield` / `.lf_options`）

| パネル | コントロール | 主な動作 / API | 対応状況 |
| --- | --- | --- | --- |
| `Log / Send or Exec an SSC` | `Clr`, `Date`, `Doc`, 入力欄, `EXEC`, ログ表示欄 | `.ssc` 末尾 → `POST /api/scripts/run`、その他単一行 → `POST /api/scripts/direct`（複数行は拒否）、結果ログ追記 | **フェーズ1で対応**（`Date`/`Doc` 挿入は骨格・フェーズ2） |
| `Options` | `Lang` Combobox（10種） | `core.setAppLanguage`（設定保存のみ） | フェーズ1で対応（配置・保存） / Stellarium 送信は未対応（フェーズ2） |
| `Options` | `仮名` チェックボックス | `update_gui_label_supported_ruby` | 未対応（フェーズ4：Stellarium 25+ 主体で要否確認） |
| `Options` | `外部Editor` チェックボックス | `AppSettingsData::externalEditor` | フェーズ1で対応（保存） / 外部エディタ起動はフェーズ4で対応 |

### 4.11 ダイアログ・サブ機能（`misato-gui.tcl` / `isc-proc.tcl`）

| ダイアログ / 機能 | 概要 | 対応状況 |
| --- | --- | --- |
| リモート接続先選択（`.dlg_remote`） | `list_host.txt` 読込、直接入力、Large GUI 選択 | 未対応（フェーズ4：フェーズ1は `--mode remote` と設定タブで指定可能） |
| 動作モード/GUIサイズ選択（`.dlg_selmode`） | Navigation / Dome 選択、Large GUI チェック | 未実装（`--mode`/設定タブで代替） |
| Standby / Exit メニュー（`.dlg_stdby_mode`） | 省電力待機、全終了、Navi/Dome 切替、再起動 | フェーズ4で対応 |
| 非常用終了メニュー（`urgent_exit_or_reboot`） | 閉じるボタン押下時のメニュー | フェーズ4で対応 |
| 全初期化進捗ダイアログ | `send_ssc_to_initialize_all` 進捗表示 | 未対応（フェーズ2〜4） |
| 接続エラー/上限超過/NaN 再試行ダイアログ | 未接続、Remote ID 上限、再試行 | 未対応（フェーズ4：フェーズ1はログ欄へ通知） |
| 内蔵テキストエディタ（`open_isc_text_editor`） | 保存確認、変更フラグ、Ctrl+S | 未対応（フェーズ3〜4） |

---

## 5. `date-gui.tcl` 棚卸し（全パネル）

| labelframe / ブロック | 要素・機能 | 使用 `.ssc` / データファイル | 対応状況 |
| --- | --- | --- | --- |
| `Date Time Info` | スクリーン日時、場所、UTC、太陽/薄明/月時刻 | `GET /api/main/status`, `_tmp_SunPlanetsTime.isc.txt`, `_tmp_MoonTime.isc.txt`, `getMoonTime.ssc`, `getSunPlanetsTime.ssc`, `_tmp_count_*.isc.txt` | フェーズ3で対応（グリッド自動更新 `.ssc` 4本は正本不在のため未結線） |
| `Set Date Time` | `即送信`、`SEND`、`取消`、年月日・時分秒 桁別 `+`/`-` | `core.setDate`（Host+光害制御ON時は 250ms 後 `updateLightMoonPollution.ssc`） | フェーズ3で対応 |
| `Planets Rise/Transit/Set` | コンパクト表示（`詳`・金/木/土）／詳細表示（水〜海の出/南中/没） | `_tmp_SunPlanetsTime.isc.txt` | フェーズ3で対応 |
| `PC Info` | PC 日付時刻ライブ表示、日付/時刻 `SET` | `core.setDate` | フェーズ3で対応 |
| `Scheduling / Automatic Parameter Adjustment` | `薄明・月明・光害を制御`、`朝薄明で太陽系ON`（Host のみ表示） | `flag_light_moon_pollution`, `flag_astronomical_dawn` | フェーズ3で対応（フラグファイル作成/削除のみ。常駐監視ループはフェーズ4） |
| `List of User's Time` | `編集`（フェーズ4で結線）、`本日日付も送信`、時刻プリセットボタン群 | `list_start-time.txt`（ローカル探索経路） | フェーズ3で対応（`編集` はフェーズ4） |

---

## 6. `media-gui.tcl` 棚卸し（全パネル）

| labelframe / ブロック | 要素・機能 | 使用 API / ファイル | 対応状況 |
| --- | --- | --- | --- |
| `Sky Image` | `画像選択`、`1つだけ表示`、`全Off`、`再読込`、`編集`（Host のみ・フェーズ4で結線）、画像チェックリスト | `GET http://<host>:<infoServerPort>/list_sky-image.txt`, `core.loadSkyImage` / `removeSkyImage` | フェーズ3で対応（`編集` はフェーズ4） |
| Host 時初期化 | `<ioDirectory>/media/list_sky-image.txt` が存在すれば IO ディレクトリ直下へコピー | IO ディレクトリ配下 | フェーズ3で対応 |
| 下部ログ・操作欄 | `Log`、`フォルダを開く`（Host のみ） | `QDesktopServices::openUrl` | フェーズ3で対応 |
| クローズ時解除 | 表示中の Sky Image を全て `core.removeSkyImage` で解除 | `destroy_media_gui` 準拠 | フェーズ3で対応 |

---

## 7. バックグラウンドサービス・周辺機能

| サービス / 機能 | Tcl 版の仕様 | Qt 版設計 | 対応状況 |
| --- | --- | --- | --- |
| **Stellarium HTTP クライアント（8090）** | `scripts/run`, `scripts/direct`, `main/status` | `src/network/StellariumClient.*`（`QNetworkAccessManager`、5秒タイムアウト、form-urlencoded） | フェーズ1で対応 |
| **ISC Info Server（8091）** | `/`, `/new_remote_id`, ファイル配信, 非 GET → `501` | `src/server/IscInfoServer.*`（`QTcpServer`、起動時掃除、`..` 防御、IPv4-mapped 正規化） | フェーズ1で対応 |
| **設定永続化** | `initialSettings.isc.txt` 等に分散 | `src/core/AppSettings.*`（`QSettings`） | フェーズ1で対応 |
| **`isc-prepare` 相当** | `config.ini` 確認・追記、`stellarium_version.isc.txt` 書出 | `src/core/Phase4Commands.*`, `src/ui/Phase4Services.*`（`StellariumPreparer`） | フェーズ4で対応（安全側既定OFF） |
| **`isc-scheduler` 相当** | フラグ監視（0.25秒周期）→ `.ssc` 実行 | `src/ui/Phase4Services.*`（`IscScheduler`） | フェーズ4で対応（安全側既定OFF） |
| **Stellarium 起動・終了・ウィンドウ制御** | OS 別起動・停止・最大化 | `src/ui/Phase4Services.*`（`ProcessControl`） | フェーズ4で対応（安全側既定OFF、実機未検証） |
| **`date-monitor` / `black-mask`** | 時計表示、黒マスク最前面 | `src/ui/Phase4Services.*`（`ClockOverlayWidget` / `BlackMaskWindow`） | フェーズ4で対応（実機未検証） |

---

## 8. 既存 `.ssc` / データファイル参照一覧（変更なし前提）

共有する `.ssc`（64種）は元の Tcl 版と同一のまま変更しない。

- **初期設定・環境**：`localConfig.ssc`, `localInitLocation.ssc`, `localInitMoonScale.ssc`, `localInitSettings.ssc`, `localInitSunScale.ssc`, `localInitView.ssc`, `setFlagDomeMode.ssc`, `unsetFlagDomeMode.ssc`
- **状態取得**：`getCurrentMinFps.ssc`, `getCurrentSettings.ssc`, `getCurrentSettings_0.ssc`（＋ Remote 用 `_1`〜`_9`）, `getMoonTime.ssc`, `getSunPlanetsTime.ssc`, `remote_id.ssc`
- **ラベル・方角・光害**：`createStarLabels.ssc`, `setCardinal.ssc`, `setCardinalWithRuby.ssc`, `unsetCardinal.ssc`, `updateCardinal.ssc`, `setLightPollution.ssc`, `unsetLightPollution.ssc`, `updateLightMoonPollution.ssc`, `setLandscape.ssc`
- **星座・太陽系・軌道**：`setConstellationAll.ssc`, `setEclipticConstellationAll.ssc`, `unsetConstellationAll.ssc`, `setSolarSystem.ssc`, `unsetSolarSystem.ssc`, `unsetSolarSystemLightPollution.ssc`, `initPlanetaryOrbits.ssc`, `setMercuryOrbit.ssc`, `setVenusOrbit.ssc`, `setEarthOrbit.ssc`, `unsetEarthOrbit.ssc`, `setEarthOrbitLabels.ssc`, `unsetEarthOrbitLabels.ssc`, `updateEarthOrbit.ssc`, `updateEarthOrbitLabels.ssc`, `setMarsOrbit.ssc`, `setJupiterOrbit.ssc`, `setSaturnOrbit.ssc`, `setUranusOrbit.ssc`, `setNeptuneOrbit.ssc`, `setMoonsOrbits.ssc`, `setPlanetaryOrbits.ssc`, `setMoonPlanetaryOrbits.ssc`, `setMoonScale1x.ssc`, `setSunScale1x.ssc`
- **座標線・日周運動・DSO**：`setFlagGridLines.ssc`, `unsetFlagGridLines.ssc`, `setEclipticDateLabels.ssc`, `unsetEclipticDateLabels.ssc`, `updateEclipticDateLabels.ssc`, `setSunDiurnalMotion.ssc`, `unsetSunDiurnalMotion.ssc`, `updateSunDiurnalMotion.ssc`, `setDSOImages.ssc`, `unsetDSOImages.ssc`
- **DSO ズーム（10種）**：`moveZoomToSelectedFov32.ssc`, `moveZoomToSelectedFov16.ssc`, `moveZoomToSelectedFov8.ssc`, `moveZoomToSelectedFov4.ssc`, `moveZoomToSelectedFov2.ssc`, `moveZoomToSelectedFov1.ssc`, `moveZoomToSelectedFov0.3.ssc`, `moveZoomToSelectedFov0.1.ssc`, `moveZoomToSelectedFov0.03.ssc`, `moveZoomToSelectedFov0.01.ssc`

### 8091 サーバ経由・ローカル参照データファイル

- 結果・状態：`stellarium_version.isc.txt`, `initialSettings.isc.txt`, `_tmp_currentSettings_0.isc.txt`（および `_1`〜`_9`）, `_tmp_currentMinFps.isc.txt`, `_tmp_starLabels.isc.txt`, `_tmp_SunMoonTime.isc.txt`, `_tmp_MoonTime.isc.txt`, `_tmp_SunPlanetsTime.isc.txt`, `_tmp_count_moon_info.isc.txt`, `_tmp_count_sunplanets_info.isc.txt`, `remote_id.isc.txt`
- PID / フラグ：`_tmp_date-monitor_pid.isc.txt`, `_tmp_isc-scheduler_pid.isc.txt`, `flag_light_moon_pollution`, `flag_astronomical_dawn`, `isc_remote/1`〜`9`
- ユーザ設定リスト：`list_host.txt`, `list_sky-image.txt`, `list_fov-circular.txt`, `list_start-time.txt`, `objects_spring.txt`, `objects_summer.txt`, `objects_autumn.txt`, `objects_winter.txt`, `objects_etc1.txt`, `objects_etc2.txt`, `date-monitor_conf.txt`, `exec-args.txt`, `isc-lang.txt`

---

## 9. 互換性上の注意点・未決事項

1. `POST /api/scripts/direct` には `application/x-www-form-urlencoded; charset=utf-8` とパーセントエンコードを付与して送信している。実機 Stellarium での応答確認はフェーズ2で実施する。
2. `/new_remote_id` は IPv4-mapped IPv6（`::ffff:x.x.x.x`）を IPv4 に正規化して比較する。
3. `GET /<path>` はデコード前後で `..` やバックスラッシュを拒否し、`canonicalFilePath` が IO ディレクトリ配下か検証するため、パストラバーサルは `404` となる。
4. `direct` の複数行入力は Stellarium クラッシュ防止のためアプリ側で送信を拒否する。
5. Windows / macOS 実機ビルドおよび `windeployqt` / `macdeployqt` の動作確認は今後の実機環境で実施する。
6. `isc_io/` 既定パスと Stellarium 標準 IO ディレクトリの自動連携はフェーズ4（`isc-prepare` 相当）で統合する。

---

## 10. フェーズ別対応サマリー

| フェーズ | 主な到達目標 |
| --- | --- |
| **フェーズ1（完了）** | `CMakeLists.txt` + `CMakePresets.json`、ダークテーマと全8タブ・全パネル配置、`StellariumClient`（一部ボタン実結線）、`ISC Info Server` 互換、`QSettings` 永続化、`--mode` 切替、Qt Test 4 スイート、ドキュメント 3 種 |
| **フェーズ2（完了）** | 全 Selection コントロールの `.ssc` / `direct` 結線、`objects_*.txt` 読込、`selectioninfo` HTML 整形 |
| **フェーズ3（完了）** | `date-gui.tcl` / `media-gui.tcl` 同等実装（`DatePanel` / `MediaPanel` / `DateMediaCommands` / `test_phase3_commands`） |
| **フェーズ4（完了）** | フェーズ4で対応 |
