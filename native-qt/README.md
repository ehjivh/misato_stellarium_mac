# Interstellar Console Qt（Qt 6 Widgets 版）

みさと天文台のプラネタリウム制御ソフト「Interstellar Console（ISC）」の、Windows / macOS 両対応を目指したクロスプラットフォーム・ネイティブ版です。
既存の Tcl/Tk 版 GUI を Qt 6 Widgets（C++17 + CMake）で置き換え、Stellarium 内で動く `.ssc` / `.inc` スクリプトはそのまま共有利用します。

本リポジトリにはフェーズ4（プロジェクト骨格・UI 全パネル配置・Selection 系全コントロール結線・`objects_*.txt` 読込・`selectioninfo` HTML 整形・日時 GUI・Media GUI・グリッド更新 4 本・`isc-prepare` / `isc-scheduler` / `date-monitor` / `black-mask` 相当・プロセス/ウィンドウ制御・内蔵/外部エディタ連携・Remote モード詳細・Dome 方角切替・日英 UI 切替・単体テスト 7 スイート）が含まれます。

## 対応 OS と必要環境

- 対応 OS：Windows（MSVC / MinGW）、macOS、Linux（開発・検証環境）
- 必要環境：
  - Qt 6.4 以上（使用するモジュールは `Widgets` / `Network` / `Test` のみ）
  - CMake 3.21 以上
  - C++17 対応コンパイラ（MSVC 2022、MinGW-w64 GCC、Apple Clang、GCC 等）
- 外部サードパーティライブラリは使用していません。QML も使いません。

## ビルド方法

`native-qt/` ディレクトリで実行してください。

### 共通の直接指定（特に Linux で Qt 6 がシステム導入済みの場合）

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

### プリセットを使う場合（`CMakePresets.json`）

`CMakePresets.json` 内の `CMAKE_PREFIX_PATH` は例示用のプレースホルダです。実際の Qt インストール先に合わせて書き換えるか、`CMAKE_PREFIX_PATH` をコマンドラインから上書きして使ってください。

#### Windows（MSVC 2022）

```powershell
cmake --preset windows-msvc -DCMAKE_PREFIX_PATH="C:/Qt/<version>/msvc2022_64"
cmake --build --preset windows-msvc
ctest --preset windows-msvc
```

#### Windows（MinGW）

```powershell
cmake --preset windows-mingw -DCMAKE_PREFIX_PATH="C:/Qt/<version>/mingw_64"
cmake --build --preset windows-mingw
ctest --preset windows-mingw
```

#### macOS

```bash
cmake --preset macos -DCMAKE_PREFIX_PATH="/opt/homebrew/opt/qt"
cmake --build --preset macos
ctest --preset macos
```

Homebrew 以外の Qt（Qt Online Installer 等）を使う場合は `~/Qt/<version>/macos` のように指定します。ビルドすると `build/macos/Interstellar Console Qt.app` が生成されます。

#### Linux

```bash
cmake --preset linux
cmake --build --preset linux
ctest --preset linux
```

別ディレクトリに導入した Qt を使う場合は `-DCMAKE_PREFIX_PATH=/path/to/qt` を追加してください。

## 起動方法とモード

```bash
./build/interstellar-console-qt --mode gui
```

| オプション | 内容 |
| --- | --- |
| `--mode navi` | Navigator モード（Host 扱い、Info Server 自動起動） |
| `--mode dome` | Dome モード（Host 扱い、General に「方角切替」を表示、Info Server 自動起動） |
| `--mode gui` | GUI (Rescue) モード（既定値、Host 扱い、Info Server 自動起動） |
| `--mode remote` | Remote モード（`終` ボタン非表示、Info Server は起動しない） |
| `--lang ja\|en` | UI 表示言語を指定（Stellarium 表示言語 `appLanguage` とは別） |
| `--no-fullscreen` | Dome モードでフルスクリーンを無効化し最大化を試行 |
| `--black-mask w,h,x,y` | 起動時に黒マスク最前面ウィンドウを表示 |
| `--enable-scheduler` | 内蔵常駐スケジューラ（0.25秒周期）を有効化 |
| `--prepare` | 起動時に `config.ini` 準備処理を実行 |
| `--manage-stellarium` | Stellarium プロセスの起動・終了管理を有効化 |
| `--kill` | Stellarium プロセスのみ終了して自身も終了（`wish`/`tclsh` は対象外） |
| `-h`, `--help` | 使い方を表示して終了 |

設定タブ（Configuration パネル）で変更した接続先（既定 `http://localhost:8090`）、スクリプトディレクトリ（既定 `interstellar-console`）、Info Server ポート（既定 `8091`）、IO ディレクトリ（既定 `<QStandardPaths::AppDataLocation>/isc_io`、`isc_remote/` もこの配下に作成）、起動モード、Large GUI（フォント拡大）、ウィンドウサイズ、およびフェーズ4設定（UI 言語・常駐スケジューラ・起動時 `config.ini` 準備・Stellarium プロセス管理・Stellarium 実行ファイルパス・黒マスク指定）は `QSettings`（組織名 `MisatoObservatory` / アプリ名 `InterstellarConsoleQt`）へ保存されます。MSIX パッケージのようにインストール先が読み取り専用の環境でも問題なく動作するよう、実行ファイル隣には書き込みません（NSIS 版・ポータブル実行でも同じ既定値を使用し、設定タブから任意の場所へ変更できます）。

## 現在の実装機能（フェーズ4時点）

- ダークテーマ（Tcl 版の配色に準拠）と全 8 タブ（一般／星座 春／星座 夏／星座 秋／星座 冬／天体／情報／設定）および全パネルのボタン配置
- `StellariumClient`（HTTP 8090）：
  - `Reload` ボタン：`GET /api/main/status` を実行し、日時・場所・整形済み `selectioninfo` を `Object Info` とステータスバーに表示
  - 既存 `runScript` / `sendDirectCode` に加え、`.ssc` と `direct` の混在列を 1 件ずつ順序送信する直列キュー `sendCommands` を実装
  - 独自 URL エンコードは使用せず、`encodeFormField` で区切り文字のみエンコードし `/`・`(`・`)`・引用符等はそのまま送信
- 実結線済み Selection 系コントロール（正本 `misato-gui.tcl` 準拠）：
  - `General`：初期設定（`全`/`VIEW`/`場所`/`20時`）、時刻レート、太陽系・光害、大気、天の川光量、星表現（絶対/相対）、流星群名、流星 ZHR、方角（`KANA` 時は `setCardinalWithRuby.ssc`）、風景（透）、VIEW（Navi 時、ConfigPanel と同期）、場所（惑星10種・高・緯度・経度）、最小FPS
  - `Constellation`：初期値、星座名称、星座線、星座絵 `Off`/`1`〜`5`、星座境界線、アステリズム名称、アステリズム（`Off`/`全`）、星座選択（`全88`/`黄12`/`Unset`）、黄道帯、恒星名称
  - 季節別 4 パネル（春・夏・秋・冬）：星座 `SET`/`Unset`（v25+ 英語名変換、`Bootes` 二重送信、`アルゴ船座` 4星座対応）、アステリズム `SET`/`Unset`、恒星個別ラベル `全Off`/`全ON`/各星 `Off`/`ON`（`_tmp_starLabels.isc.txt` 読込、未生成時 Host は `createStarLabels.ssc` 実行後に再読込）
  - `Solar System`：初期値、太陽系表示、太陽系天体名称、軌道（`Unset`/`全`/`惑`/`SET`/`色`/`月`/水〜海）、地球軌道、天体表示サイズ（惑星・月・太陽）、名称個別（10天体）
  - `Objects` / `Objects 1` / `Objects 2`：位置表示、カタログ選択（NGC/IC/M ビットマスク）、ヒント/ラベル、写真表示、リセット（マーカー/VIEW）、天体選択＋500ms後 `main/status` 再取得、移動&ズーム（10種、Dome 時は風景/マーカー非表示先行）、視野円 Off/ON、`list_fov-circular.txt`（4列）および `objects_*.txt` 6ファイル（3列）の探索・読込・ボタン生成
  - `Grid Lines`：初期値、座標線表示、高度方位、黄経/黄緯、黄道（`DATE`/`SET`/`Unset`）、赤経/赤緯、天の赤道、太陽日周運動、銀経/銀緯、銀河面
  - `Object Info`：`selectioninfo` HTML 整形（`<hr>` 67文字罫線、`<br>`/見出し/段落の改行化、`<sup>`/`<sub>` 変換、タグ除去、ギリシャ文字等のエンティティ展開）、`Reload`、`クリップボードへコピー`
  - `Configuration`：GUI & Info of Screen（`Off`/`GUI`/`INFO1`/`2`/`3`）、Display Gamma、Projection Mode、Disk Viewport、View FOV、Viewport X/Y、View Altitude/Azimuth、接続・表示設定の保存・適用
- 下部 `Log / Send or Exec an SSC` 欄・`Options`：
  - `Clr`、`Date`（直近設定日時の `core.setDate` 挿入）、`Doc`（公式リファレンス URL 循環表示）、`EXEC`（URL は誤送信防止のため送信拒否、`.ssc` 末尾は `scripts/run`、その他は `scripts/direct`、複数行は拒否）
  - `Lang`（`core.setAppLanguage`、`KANA`→`ja_JP`、Dome モードで言語変化時は `updateCardinal.ssc`）
- `objects_*.txt` 等の探索パス順：設定 IO ディレクトリ → `<ioDirectory>/scripts/<scriptDir>` → 絶対パスの `<scriptDir>` → OS 標準 Stellarium `scripts/<scriptDir>` → カレントディレクトリ（`.`、`./<scriptDir>`）。見つからない場合は案内表示を表示
- `ISC Info Server`（HTTP 8091 互換）：
  - `GET /` → `ok\r\n`
  - `GET /new_remote_id` → `isc_remote/1`〜`9` の排他割当（IP 単位、起動時に既存割当を掃除）
  - `GET /<path>` → IO ディレクトリ内のファイル配信（`..` 等のトラバーサルは `404` で拒否）
  - 非 `GET` → `501 Not Implemented`
  - ポート競合などで起動できない場合はログに警告を出し、アプリ本体はそのまま継続します
- 単体テスト（`tests/` 7 スイート）：`test_stellarium_client`、`test_isc_info_server`、`test_launch_mode`、`test_mainwindow_smoke`、`test_phase2_commands`、`test_phase3_commands`、`test_phase4_commands`（`config.ini` 差分追記・冪等性・`major<25` 軌道色・`FlagSaveAppLanguage` 分岐、スケジューラ位相、`black-mask` / `date-monitor_conf.txt` / `list_host.txt` / `/new_remote_id` パース、Dome 方角コマンド生成・NaN 拒否、時計モード、日英辞書双方向変換、OS 別コマンド仕様、フェーズ4引数・設定既定値）
- 日時 GUI（`DatePanel`、非モーダル `QDialog`、`date-gui.tcl` 準拠）：
  - `Date Time Info`：`GET /api/main/status`（500ms 周期、`fetchMainStatusSilent`）からスクリーン日時・場所・UTC を更新。Host は時刻変化時に `getSunPlanetsTime.ssc` / `getMoonTime.ssc` に続けてグリッド更新 `.ssc` 4 本（`updateEclipticDateLabels.ssc` / `updateSunDiurnalMotion.ssc` / `updateEarthOrbit.ssc` / `updateEarthOrbitLabels.ssc`）を直列実行し、`_tmp_SunPlanetsTime.isc.txt` / `_tmp_MoonTime.isc.txt` を 8091 GET（`stellariumHost` + `infoServerPort`、5秒タイムアウト）して表示更新（カウンタファイル `_tmp_count_*.isc.txt` 書出）。Remote は同カウンタを監視して再取得
  - `Set Date Time`：入力欄クリック/`+/-`/PC `SET`/ユーザ時刻で入力モード ON、`即送信`、`SEND`、`取消`、年（1000/100/10/1）・月（10/1）・日（10/1）・時（10/1時間）・分（10/1分）・秒（10/1秒）の桁別 `+/-` ボタン（繰り上がり・借り・月末/年クランプ対応）。送信は `core.setDate("YYYY-MM-DDTHH:MM:SS","local")` の direct 1 行（Host かつ光害制御 ON 時は 250ms 後に `updateLightMoonPollution.ssc` を実行）
  - `Planets Rise/Transit/Set`：コンパクト表示（`詳`・金/木/土の出没）と詳細表示（水〜海の出/南中/没、`コンパクト表示`）の切替
  - `PC Info`：PC 日付時刻ライブ表示、日付 `SET` / 時刻 `SET`
  - `Scheduling / Automatic Parameter Adjustment`（Host 時のみ表示・動作）：`薄明・月明・光害を制御` / `朝薄明で太陽系ON` の 2 チェック状態保持と、IO ディレクトリ直下へのフラグファイル（`flag_light_moon_pollution` / `flag_astronomical_dawn`）の作成・削除。内蔵常駐スケジューラ（`IscScheduler`）有効時は自動連動実行
  - `List of User's Time`：ローカル探索経路から `list_start-time.txt` 読込（不在/0件時は `NOW` と `20:00`）、`本日日付も送信` チェック、プリセット押下で即送信、`編集` ボタンで内蔵/外部エディタ起動
- Media GUI（`MediaPanel`、非モーダル `QDialog`、`media-gui.tcl` 準拠）：
  - Host 時初期化：`<ioDirectory>/media/list_sky-image.txt` が存在する場合のみ `<ioDirectory>/list_sky-image.txt` へ上書きコピー（無ければコピーせずログに出して 8091 GET を試行）
  - `Sky Image`：8091 GET（`stellariumHost` + `infoServerPort`）で `list_sky-image.txt` を読込（6列未満・`#`・空行無視、相対パスは `<scriptDir>/media/<filename>`、絶対パス・ドライブレターは `\`→`/`、既定 `rotation=0` / `minRes=2.5` / `maxBright=-14`）。チェック ON/OFF で `core.loadSkyImage` / `core.removeSkyImage` を直列キュー送信
  - `1つだけ表示`（Solo）、`全Off`、`再読込`、`編集`（Host 時のみ表示・内蔵/外部エディタ起動）、下部 Log 欄、`フォルダを開く`（Host 時のみ表示、`<ioDirectory>/media` または `<ioDirectory>`）
  - クローズ時：表示中の Sky Image を全て `core.removeSkyImage` で解除し、ログへ記録（`destroy_media_gui` 準拠）
- フェーズ4実装機能（`Phase4Commands` / `Phase4Services` / 各パネル結線）：
  - `config.ini` 準備（`StellariumPreparer`）：`initialSettings.isc.txt` 読込、不足項目のみ追記（冪等）、既存 `config.ini` がある場合のみ `config.ini.isc-backup` へ初回バックアップ、`stellarium_version.isc.txt` 書出
  - 内蔵常駐スケジューラ（`IscScheduler`、既定 OFF）：250ms 周期で位相 0（`flag_light_moon_pollution`→`updateLightMoonPollution.ssc`）/ 位相 1（`flag_astronomical_dawn`→`setSolarSystem.ssc` 後に `flag_light_moon_pollution`→`updateLightMoonPollution.ssc`）を判定実行
  - プロセス・ウィンドウ制御（`ProcessControl`、既定 OFF）：`--full-screen yes/no` 付き起動、終了（`stellarium` のみ対象）、最大化/最小化/復帰（macOS は `osascript`、Windows は PowerShell 1 行スクリプト）、外部エディタ（Windows `notepad.exe` / macOS `open -a TextEdit` / その他 `emacs`）
  - 設定タブ（`ConfigPanel`）：`localConfig.ssc` 等 5 ファイル編集、`フォルダを開く`、フェーズ4設定 UI（UI 言語・常駐スケジューラ・起動時 `config.ini` 準備・プロセス管理・Stellarium 実行ファイル・黒マスク指定）、明示実行ボタン群（設定 OFF でも押下実行可：`config.ini準備を実行` / `Stellarium起動` / `Stellarium終了` / `ウィンドウ最大化` / `ウィンドウ最小化` / `ウィンドウ復帰` / `黒マスク表示/非表示` / `ホスト追従`）
  - `ObjectsPanel` / `ObjectsPagePanel` の `list_fov-circular.txt` および `objects_*.txt` 6 件の `編集` ボタン、内蔵エディタ（`QPlainTextEdit`、保存ボタン、`Ctrl+S`、未保存確認）および外部エディタ連携
  - `GeneralPanel` Dome 方角切替（切替秒入力・`＜`/`＞`・0〜99 クランプ・`0`/`90`/`180`/`270` で現在高度維持 `core.moveToAltAzi('<alt>','<az>',<duration>)` 送信、高度 >89.99999 は 89.99999 に丸め、NaN/非有限拒否）
  - 時計オーバーレイ（`ClockOverlayWidget` / `ClockWindowController`）：`Off` / `A` / `B` / `ON` / `調整`。最前面・枠なし・黒背景で `date-monitor_conf.txt` 準拠（`#ff5010`・円弧文字回転配置・調整時十字線）、`Esc` で閉じる、500ms 更新
  - 黒マスク（`BlackMaskWindow`）：最前面・枠なし・黒背景、5 秒周期監視（3 回連続失敗で自動クローズ）、`Esc` / ダブルクリックで閉じる
  - 待機・終了メニュー（`終` ボタン）：開く際に `timerate=0` と `core.setMinFps(0.2)` を送信。全終了 / Navi/Dome 切替 / GUI 再起動 / Screen 最小化 / GUI 最小化 / 操作へ戻る。Host 時の閉じるボタンは非常用終了メニュー（キャンセルで閉じない）
  - Remote モード詳細：起動時および設定適用での Remote 切替時に接続先選択ダイアログ（`list_host.txt` 一覧＋直接入力＋Large GUI＋`編集`）、8091 へ `GET /new_remote_id`（1..9 のみ有効）、接続時および手動「ホスト追従」ボタンでの `getCurrentSettings_<id>.ssc`→`_tmp_currentSettings_<id>.isc.txt` 取得と `FlagDomeMode` 追従
  - 日英 UI 切替：`Options` 欄と設定タブの `UI言語`（`ja`/`en`）、`--lang` 連動、主要ラベルの即時書換

## 安全側の既定と Tcl 版との差異

常駐ループ・プロセス管理・`config.ini` 書換は誤動作時に実機運用へ影響するため、安全側の既定（**既定 OFF**）としています。

| 項目 | Tcl 版 | Qt 版（安全側既定・差異） |
| --- | --- | --- |
| 自動機能・管理機能の既定 | ランチャーで常駐・書換・起動管理を自動実行 | `schedulerEnabled=false`、`prepareOnStartup=false`、`manageStellariumProcess=false`（明示設定または引数・ボタン押下時のみ動作） |
| `config.ini` 追記方式 | 不足が 1 つでもあれば全項目を再追記 | 不足項目のみを末尾へ追記（既存行は書き換えず冪等）。書込前に `config.ini.isc-backup` へコピー（既存バックアップは上書きしない） |
| `StellariumPreparer` の対象 IO ディレクトリ | Win/Mac 固定、その他は空文字 | Win `%USERPROFILE%/AppData/Roaming/Stellarium`、Mac `~/Library/Application Support/Stellarium`、その他は `settings.ioDirectory` へフォールバックしログ明記 |
| スケジューラのフラグ探索先と開始時処理 | Stellarium IO ディレクトリを参照、起動時に既存フラグを削除 | `settings.ioDirectory` を参照（フェーズ3のフラグ書出先と一致）。開始時に既存フラグを削除しない。**既存の `isc-scheduler` と併用する場合は本機能を OFF にすること** |
| 全終了メニュー / `--kill` | `stellarium`・`wish`・`tclsh` を停止 | `manageStellariumProcess` 有効時のみ `stellarium` を終了し、無効時は自アプリのみ終了。`--kill` も `stellarium` のみ対象（`wish`/`tclsh` は終了しない） |
| 時計（`date-monitor`） | 影描画・`source` 文読込あり、Stellarium 取得失敗時は即終了 | 影描画を省略し、`source` 行は読み込まず無視してログ記録。取得失敗時は PC 時刻へフォールバックし初回のみログ出力（即終了しない） |
| 黒マスク（`black-mask`） | 1 回の応答失敗で即終了 | 5 秒周期監視で **3 回連続失敗** したときに自動クローズ（誤検知抑止） |
| 編集ファイル不在時 | 内蔵エディタで新規作成 | `ioDirectory` 直下への作成可否をログに記録し、新規作成せず中止 |
| Remote 接続先選択キャンセル / ID 取得 | キャンセルや上限超過で即終了 | キャンセル時は従来設定で継続しログ。ID 取得失敗/上限時は ID なしで継続しログ。取得した ID は `getCurrentSettings_<id>.ssc`（ホスト追従）で使用（その他の自動同期経路は未実装） |
| Remote `FlagDomeMode` 追従 | 起動時取得 | 接続時および手動「ホスト追従」ボタン押下時のみ実行（常時監視はしない） |
| 日英 UI 切替辞書 | `transl.ja/en.tcl` 全件 | 主要ラベルの双方向辞書（`Phase4Commands`）。辞書未登録ラベルは日本語のまま維持 |

## インストーラー

本プロジェクトは CMake の `install()` / `CPack` と、各 OS 向けの Qt 展開ツールを組み合わせてインストーラーを生成します。

> **重要:** **CPack 単体では Qt 本体の DLL / framework / プラグインは同梱されません。**  
> Windows では `windeployqt`、macOS では `macdeployqt` を先に実行してから `cpack` を呼んでください。`packaging/` 配下のスクリプトを使うとこの順序をまとめて実行できます。

### 成果物の命名規則

パッケージ名は `InterstellarConsoleQt`、ベンダー名は `Misato Observatory`、バージョンは `native-qt/CMakeLists.txt` の `project(... VERSION ...)` から自動取得します。

| OS | 形式 | ファイル名規則 |
| --- | --- | --- |
| Windows | NSIS インストーラー | `InterstellarConsole-<version>-windows-x64.exe`（環境に応じ `x86` / `arm64`） |
| Windows | MSIX パッケージ | `InterstellarConsole-<version>-windows-x64.msix` |
| macOS | DMG ディスクイメージ | `InterstellarConsole-<version>-macos.dmg` |
| Linux（検証用） | TGZ アーカイブ | `InterstellarConsole-<version>-linux-<arch>.tar.gz` |

いずれのパッケージにも `README.md` と Qt の LGPL v3 案内ファイル（`packaging/LICENSE.Qt.txt`）が同梱されます。

### Windows（NSIS `.exe` インストーラー）

前提：CMake 3.21 以上、Qt 6.4 以上、Visual Studio 2022（または MinGW-w64）、NSIS 3.03 以上（`makensis.exe`）。  
なお、NSIS が未導入の環境でも CMake の configure は失敗しません（既定ジェネレータが `ZIP` に切り替わります）。

#### 生成手順

`native-qt/` ディレクトリで PowerShell を開き、`packaging\windows\build-installer.ps1` を実行します。

```powershell
# MSVC 2022 を使う場合（既定）
powershell -ExecutionPolicy Bypass -File .\packaging\windows\build-installer.ps1 -QtDir "C:\Qt\<version>\msvc2022_64"

# 環境変数 QT_DIR を指定する場合
$env:QT_DIR = "C:\Qt\<version>\msvc2022_64"
powershell -ExecutionPolicy Bypass -File .\packaging\windows\build-installer.ps1

# MinGW を使う場合
powershell -ExecutionPolicy Bypass -File .\packaging\windows\build-installer.ps1 -QtDir "C:\Qt\<version>\mingw_64" -Preset windows-mingw
```

Windows の既定の実行ポリシーではローカルの `.ps1` がブロックされる場合があります。上記のように `-ExecutionPolicy Bypass` で一時回避するか、必要に応じて `Set-ExecutionPolicy -Scope CurrentUser RemoteSigned` を設定してください。

インストーラーは日本語／英語表示（Windows の表示言語に応じて自動選択）、アンインストーラー、および以下の機能を備えます。既定のインストール先は `C:\Program Files\InterstellarConsoleQt`（`bin\interstellar-console-qt.exe`）です。

- **アイコン配置済み**：実行ファイル埋め込み用 `packaging/windows/appicon.ico`（Navigator 由来）およびインストーラー本体／モード別ショートカット用 `packaging/icons/icon48_{b,g,s,p}.ico` は配置済みで、`CMakeLists.txt` 経由で自動組み込みされます。
- **4 モード別ショートカット（デスクトップ／スタートメニュー）**：デスクトップおよびスタートメニュー（`Interstellar Console Qt` フォルダ）に、Tcl 版ランチャーと衝突しない Qt 付き名称・モード別アイコンで以下のショートカットを自動作成し、アンインストール時に削除します（単一ショートカット作成設定との重複は整理済み）。
  - `isc_qt_navigator`（`--mode navi`、`icons\icon48_b.ico`：青）
  - `isc_qt_dome`（`--mode dome`、`icons\icon48_g.ico`：金）
  - `isc_qt_gui`（`--mode gui`、`icons\icon48_s.ico`：銀）
  - `isc_qt_remote`（`--mode remote`、`icons\icon48_p.ico`：桃）
- **前提条件チェック（日英併記）**：
  - Windows 10（ビルド番号 `10240`）未満の場合はエラーダイアログを表示して中止します。
  - `C:\Program Files\Stellarium` が見つからない場合は、Stellarium（`25.4-qt5` / For all users / 既定インストール先）前提の警告ダイアログを表示します（ネイティブ版は Stellarium の `scripts` 配下へ配置しないため、Yes で続行／No で中止）。
- **完了メッセージ**：インストール完了画面に、質問・不具合はみさと天文台へ連絡する旨（日英併記）を表示します。

#### SmartScreen 警告とコード署名

- 現在配布するインストーラーは **未署名** です。そのため Windows で実行すると Microsoft Defender SmartScreen が「Windows によって PC が保護されました」と警告を表示する場合があります。
- 配布元を信頼できる場合に限り、「詳細情報」→「実行」でインストールを進められます。
- 外部へ広く一般配布する場合や組織端末での警告を抑止したい場合は、**コード署名証明書（EV または OV）による `signtool` 署名が必要** です（内部検証や限定配布のみなら未署名でも動作します）。

### Windows（MSIX 配布）

既存の Win32（Qt 6 Widgets）アプリをコード変更（UWP 化）せずに **Desktop Bridge（フルトラスト方式）** でそのままパッケージ化します。マニフェスト雛形は [`packaging/windows/msix/AppxManifest.xml.in`](packaging/windows/msix/AppxManifest.xml.in)、生成スクリプトは [`packaging/windows/build-msix.ps1`](packaging/windows/build-msix.ps1) にあります。

MSIX のインストール先（`C:\Program Files\WindowsApps\...`）は **読み取り専用** です。そのため本アプリでは設定を `QSettings`（Windows レジストリ／AppData 仮想化）、IO ディレクトリ（`isc_io/` およびその配下の `isc_remote/`）の既定値を `QStandardPaths::AppDataLocation` 配下に統一しており、実行ファイル隣には書き込みません（NSIS 版・ポータブル実行でも同じ既定値で動作します）。

#### NSIS（`.exe`）との使い分け

| 観点 | NSIS（`.exe`） | MSIX（`.msix`） |
| --- | --- | --- |
| 配布経路 | Web ダウンロード、共有フォルダ、USB 等の直接配布 | 自己署名によるサイドローディング、自己ホスト `.appinstaller`、将来的に Microsoft Store |
| 更新方法 | 新版インストーラーを手動再実行して上書き | `.appinstaller`（自己ホスト）または Microsoft Store による差分更新・自動更新 |
| アンインストール時のデータ残存 | `QSettings`（レジストリ）と AppData 配下の `isc_io/` は残る | MSIX 管理下の仮想化領域・パッケージデータは削除される（明示的に別パスを指定した `isc_io/` は残る） |
| 書き込み先 | 既定は `QStandardPaths::AppDataLocation/isc_io`（Program Files へは書かない） | インストール先は読み取り専用。`QSettings` と `AppDataLocation/isc_io` を使用 |
| コード署名 | 未署名でも実行可能（SmartScreen 警告あり） | **署名必須**（未署名パッケージは Windows にインストールできない） |

#### アイコン画像（配置済み・モード別構成）

`native-qt/packaging/windows/msix/Assets/` 配下に、ルート用 PNG 3 種および 4 起動モード別サブディレクトリ（`navigator/`・`dome/`・`gui/`・`remote/`、高 DPI 用 `.scale-200.png` を含む）のアイコン画像が **配置済み** です。

`AppxManifest.xml.in` では `<Properties><Logo>` に `Assets\navigator\StoreLogo.png` を指定し、`<Applications>` に以下の 4 モード別 `<Application>` エントリ（同一の `bin\interstellar-console-qt.exe`）を定義しています。

| Id | DisplayName | 起動引数（`uap10:Parameters` / `desktop:ParameterGroup`） | ロゴ参照先 |
| --- | --- | --- | --- |
| `Navigator` | `ISC Navigator` | `--mode navi` | `Assets\navigator\`（青） |
| `Dome` | `ISC Dome` | `--mode dome` | `Assets\dome\`（金） |
| `Gui` | `ISC GUI` | `--mode gui` | `Assets\gui\`（銀） |
| `Remote` | `ISC Remote` | `--mode remote` | `Assets\remote\`（桃） |

各ディレクトリには以下の PNG が含まれます（差し替え時は同サイズで上書きしてください）。

| ファイル名 | 必須 / 任意 | サイズ (px) | 用途 |
| --- | --- | --- | --- |
| `StoreLogo.png` | **必須** | 50 × 50 | アプリ一覧・Store 向けロゴ（`<Properties><Logo>` は `navigator\StoreLogo.png`） |
| `Square44x44Logo.png` | **必須** | 44 × 44 | タスクバー・アプリ一覧アイコン |
| `Square150x150Logo.png` | **必須** | 150 × 150 | スタートメニューの中サイズタイル |
| `Wide310x150Logo.png` | 任意 | 310 × 150 | ワイドタイル（マニフェストへ `<uap:DefaultTile Wide310x150Logo=...>` を追加した場合） |
| `*.scale-200.png` 等 | 配置済み | 各基準の 200% | 高 DPI ディスプレイ向けの鮮明化（例: `Square150x150Logo.scale-200.png` は 300 × 300） |

参考：将来、正方形の高解像度マスター画像（例: `icon-1024.png`、背景透過推奨）から再生成する場合の例を示します。

```bash
# ImageMagick を使う場合
mkdir -p native-qt/packaging/windows/msix/Assets
magick icon-1024.png -resize 50x50   native-qt/packaging/windows/msix/Assets/StoreLogo.png
magick icon-1024.png -resize 44x44   native-qt/packaging/windows/msix/Assets/Square44x44Logo.png
magick icon-1024.png -resize 150x150 native-qt/packaging/windows/msix/Assets/Square150x150Logo.png
```

```bash
# Python（Pillow）を使う場合
python3 - <<'EOF'
from pathlib import Path
from PIL import Image

out = Path("native-qt/packaging/windows/msix/Assets")
out.mkdir(parents=True, exist_ok=True)
src = Image.open("icon-1024.png").convert("RGBA")
for name, size in [
    ("StoreLogo.png", (50, 50)),
    ("Square44x44Logo.png", (44, 44)),
    ("Square150x150Logo.png", (150, 150)),
]:
    src.resize(size, Image.Resampling.LANCZOS).save(out / name)
EOF
```

#### 自己署名証明書の作成手順

当面は自己署名証明書で署名して配布する想定です。証明書（`.pfx` / `.cer`）とパスワードは **絶対にリポジトリへコミットしない** でください（`.gitignore` にも登録済み）。

> `Subject` の値（例: `CN=Misato Observatory`）は、`AppxManifest.xml` の `Publisher` 属性と **完全一致** させる必要があります。

```powershell
# 1. コード署名用の自己署名証明書を作成（CurrentUser ストア）
$cert = New-SelfSignedCertificate `
    -Type Custom `
    -Subject "CN=Misato Observatory" `
    -KeyUsage DigitalSignature `
    -FriendlyName "Interstellar Console Qt MSIX Dev Cert" `
    -CertStoreLocation "Cert:\CurrentUser\My" `
    -TextExtension @("2.5.29.37={text}1.3.6.1.5.5.7.3.3", "2.5.29.19={text}") `
    -NotAfter (Get-Date).AddYears(2)

# 2. 署名者用の PFX（秘密鍵を含む）を書き出す（厳重保管・配布禁止）
$password = Read-Host -Prompt "PFX のパスワードを入力" -AsSecureString
Export-PfxCertificate `
    -Cert $cert `
    -FilePath "C:\path\to\outside-repo\isc-msix.pfx" `
    -Password $password

# 3. 利用者配布用の公開証明書（.cer、秘密鍵なし）を書き出す
Export-Certificate `
    -Cert $cert `
    -FilePath "C:\path\to\outside-repo\isc-msix.cer"
```

#### 生成手順

前提：CMake 3.21 以上、Qt 6.4 以上（`bin\windeployqt.exe` を含む）、Visual Studio 2022（または MinGW-w64）、Windows 10/11 SDK（`makeappx.exe` / `signtool.exe`）。上記 `Assets\` 配下のアイコン PNG は配置済みです（`build-msix.ps1` で存在確認を実施します）。

`native-qt/` ディレクトリで PowerShell を開き、`packaging\windows\build-msix.ps1` を実行します。`makeappx.exe` / `signtool.exe` は `PATH` および `Windows Kits\10\bin` 配下を自動探索します（明示指定は `-WindowsSdkBinDir` または環境変数 `WINDOWS_SDK_BIN_DIR`）。

```powershell
# 署名付き生成（パスワードは環境変数 MSIX_CERT_PASSWORD のみで渡す）
$env:QT_DIR = "C:\Qt\<version>\msvc2022_64"
$env:MSIX_CERT_PATH = "C:\path\to\outside-repo\isc-msix.pfx"
$env:MSIX_CERT_PASSWORD = "<PFX パスワード>"
powershell -ExecutionPolicy Bypass -File .\packaging\windows\build-msix.ps1

# 証明書未指定（パッケージ構造の確認のみ・警告が出る／そのままではインストール不可）
powershell -ExecutionPolicy Bypass -File .\packaging\windows\build-msix.ps1 -QtDir "C:\Qt\<version>\msvc2022_64"
```

スクリプトは MSVC ビルド時に MSIX 内で実行できない `vc_redist` インストーラを混入させないため、`windeployqt` に `--no-compiler-runtime` を付けています。クリーンな Windows 環境で VC++ ランタイム不足が発生する場合は、事前に Microsoft Visual C++ 2015–2022 再頒布可能パッケージ（x64）を導入するか、Store 配布時に `Microsoft.VCLibs` フレームワーク依存をマニフェストへ追加してください。

実行ポリシーでブロックされる場合は、上記のように `-ExecutionPolicy Bypass` で一時回避するか、`Set-ExecutionPolicy -Scope CurrentUser RemoteSigned` を設定してください。

#### インストール手順（自己署名時の証明書信頼登録と注意）

自己署名証明書で署名した `.msix` をインストールするには、先に利用者側の端末で **公開証明書（`.cer` のみ）** を信頼登録する必要があります。

```powershell
# 管理者権限の PowerShell で実行（推奨: 影響範囲が狭い TrustedPeople）
Import-Certificate -FilePath ".\isc-msix.cer" -CertStoreLocation "Cert:\LocalMachine\TrustedPeople"

# 環境やポリシーによって TrustedPeople で解決しない場合は Root を使う選択肢もある
# Import-Certificate -FilePath ".\isc-msix.cer" -CertStoreLocation "Cert:\LocalMachine\Root"
```

**安全性上の注意：**
- `TrustedPeople`（信頼されたユーザー）は対象の発行元パッケージに限定して信頼するため、`Root`（信頼されたルート証明機関）より影響範囲が小さく安全です。原則として `TrustedPeople` を優先してください。
- `Root` へ登録した証明書は TLS やコード署名全般で広く信頼されてしまいます。秘密鍵（`.pfx`）を **絶対に利用者へ配布せず**、署名者端末・CI Secrets のみで厳重管理してください。
- 証明書の利用を終えた端末や漏洩が疑われる場合は、証明書マネージャー（`certlm.msc`）または `Remove-Item` で速やかに削除してください。

証明書登録後、`.msix` をダブルクリック（App Installer が起動）するか、PowerShell で次を実行してインストールします。

```powershell
Add-AppxPackage -Path ".\InterstellarConsole-<version>-windows-x64.msix"
```

#### Microsoft Store 配布へ進む場合の前提

一般向け配布で自己署名証明書の信頼登録を避ける場合、将来候補として Microsoft Store 配布があります。

- Microsoft Partner Center での開発者アカウント登録とアプリ名の予約が必要。
- `AppxManifest.xml` の `<Identity>`（`Name` / `Publisher`）と `<PublisherDisplayName>` を、Partner Center が発行する値へ変更する。
- Store へ提出（`.msix` / `.msixupload`）した後の **コード署名は Microsoft Store 側が行う** ため、自己署名証明書や利用者側の信頼登録は不要になる。
- Desktop Bridge（`runFullTrust` 制限付き機能）を使うため、提出時に理由説明と追加審査が入る。
- 依存関係として `Microsoft.VCLibs.140.00.UWPDesktop` 等の明示が必要になる場合がある。

#### `.appinstaller` による自動更新（自己ホスト）の概要

Microsoft Store を使わず、天文台内サーバや自社 HTTPS サーバで自動更新を運用する選択肢として `.appinstaller` ファイル配布があります。

- 構成：`InterstellarConsoleQt.appinstaller`（XML）を Web サーバに置き、その中に自身の URI（`Uri`）と最新 `.msix` の URI（`MainPackage`）、更新チェック方針（例: `<UpdateSettings><OnLaunch HoursBetweenUpdateChecks="0" /></UpdateSettings>`）を記述する。
- 配布条件：
  - `.msix` は利用者端末で信頼済みの証明書（自己署名 `.cer` 登録済み、または商用コード署名証明書）で署名すること。
  - ホスティングサーバは **HTTPS**（推奨）、適切な MIME タイプ（`.msix` → `application/msix`、`.appinstaller` → `application/appinstaller`）、およびバイト範囲リクエスト（`Accept-Ranges: bytes`）に対応すること。
- 利用者は最初に `.appinstaller` を開いてインストールすれば、以降は起動時などに更新版が自動検知・適用されます。

### macOS（DMG ディスクイメージ）

前提：CMake 3.21 以上、Qt 6.4 以上（`bin/macdeployqt` を含む）、Xcode Command Line Tools。  
`CMakeLists.txt` の `MACOSX_BUNDLE` 設定と `packaging/macos/Info.plist.in` により、Bundle Identifier（`jp.misato.interstellar-console-qt`）、表示名（`Interstellar Console Qt`）、最小 macOS バージョン（既定 `12.0`）、およびアプリアイコン（配置済みの `packaging/macos/AppIcon.icns`、`Contents/Resources/AppIcon.icns` へ自動組み込み）が設定されます。

#### 生成手順

`native-qt/` ディレクトリで `packaging/macos/build-dmg.sh` を実行します。

```bash
# 引数で Qt パスを渡す場合（例: Homebrew Qt）
./packaging/macos/build-dmg.sh /opt/homebrew/opt/qt

# 環境変数 QT_DIR で渡す場合（例: Qt Online Installer）
QT_DIR="$HOME/Qt/<version>/macos" ./packaging/macos/build-dmg.sh
```

スクリプトは `macdeployqt` を **`-dmg` オプションなし** で実行して `.app` バンドル内に Qt framework / プラグインを展開し、その後 `cpack -G DragNDrop` で DMG を 1 つだけ生成します（DMG の二重生成を避け、`/Applications` シンボリックリンク・`README.md`・`LICENSE.Qt.txt` をまとめて配置するため）。

#### Gatekeeper 警告・コード署名・公証（Notarization）

- 現在生成される `.app` / `.dmg` は **未署名・未公証** です。そのため macOS で開くと Gatekeeper により「開発元を検証できないため開けません」等の警告が表示される場合があります。
- 手元で動作を確認する場合は、Finder で右クリック（Control+クリック）→「開く」、または「システム設定」→「プライバシーとセキュリティ」から許可して起動します。
- 外部へ一般配布する場合は、**Apple Developer ID Application 証明書によるコード署名と、`notarytool` による公証（および `stapler staple`）が実質必須** です。手順の概要は次の通りです。
  1. `macdeployqt` 実行後の `.app` を `codesign --deep --force --options runtime --timestamp` で署名する。
  2. `cpack -G DragNDrop` で DMG を作成し、DMG 自体も `codesign` で署名する。
  3. `xcrun notarytool submit <dmg> --wait` で Apple へ提出し、承認後に `xcrun stapler staple <dmg>` でチケットを添付する。

### Linux（CPack TGZ によるパッケージ検証）

Linux ではインストーラー形式の配布は対象外ですが、CMake / `install()` / `CPack` 構成の確認として TGZ を生成できます。

```bash
cmake --preset linux
cmake --build --preset linux
ctest --preset linux
(cd build/linux && cpack -G TGZ)
tar -tzvf build/linux/InterstellarConsole-*-linux-*.tar.gz
```

### GitHub Actions での自動生成

Windows / macOS のマトリクスビルド・テスト・インストーラー生成・Release 添付用のワークフローは、リポジトリ直下の `.github/workflows/build-native-qt.yml`（Build Native Qt Installers、windows-2022 / macos-15、Qt 6.8.1）へ配置済みです。案ファイルの正本は [`packaging/github-actions-build.yml`](packaging/github-actions-build.yml) であり、修正時は配置済みワークフローと両方へ同じ変更を入れてください。

- 手動実行（`workflow_dispatch`）の入力は `publish_release`（切り替え、既定オフ。オンで Release の作成・添付まで行います）、`release_version`（`v` 付き・なし両対応）、`prerelease`（切り替え、既定オン）です。Release 本文は固定文面であり、生成ノートは使いません。
- `main` ブランチへの push / PR / 手動実行では成果物（`.exe` / `.msix` / `.dmg`）が Actions Artifact として保存されます（MSIX 用は `build-msix` ジョブ → Artifact 名 `installer-windows-msix`）。
- `v*` 形式のタグ push 時には、`contents: write` 権限を用いて GitHub Release へ成果物と `SHA256SUMS.txt` が自動添付されます。
- 署名・公証用の Secrets は未設定でもそのまま動作し（未署名成果物を生成）、必要な Secrets を登録した場合のみ署名・公証ステップが実行されます。MSIX 署名には `WINDOWS_MSIX_CERT_PFX_BASE64` / `WINDOWS_MSIX_CERT_PASSWORD`（任意で `WINDOWS_MSIX_PUBLISHER` / `WINDOWS_MSIX_TIMESTAMP_URL`）を使い、未設定時は未署名 MSIX の生成と警告に留めます。登録する Secret 名の一覧はワークフローファイル冒頭コメントを参照してください。
- `build-msix` ジョブに必要な `native-qt/packaging/windows/msix/Assets/` 配下のアイコン PNG（ルートおよび 4 モード別）は配置済みです。

### Qt LGPL v3 に関する前提

- 本アプリは **Qt 6 を動的リンク** して配布する前提です（`windeployqt` / `macdeployqt` は DLL / framework を同梱する形式）。
- 同梱する [`packaging/LICENSE.Qt.txt`](packaging/LICENSE.Qt.txt) にはライセンス種別・LGPL v3 本文と Qt ソースコードの入手先・同梱時の注意を記載しています（Qt 本体のライセンス全文は複製していません）。
- 配布時は動的リンクを維持し、利用者が Qt 共有ライブラリを差し替えられる状態を保ってください。静的リンクで配布する場合は、Qt 商用ライセンスまたは LGPL v3 の再リンク義務への対応が必要です。

## 既知の制限・未検証・未実装（フェーズ4時点）

- **ビルド・実機未検証**：本環境には Qt 6 が未導入のためコンパイル・`ctest` 未実行です。実機でのビルド・起動・Stellarium 実通信・インストーラ確認が必要です。MSIX は署名証明書未設定のため未署名であり、このままではインストールできません。
- **実機未検証項目（フェーズ4機能）**：
  - Stellarium プロセス管理（起動・`taskkill`/`pkill` 終了・Windows PowerShell 1 行スクリプトによるウィンドウ制御）
  - macOS での `osascript`（System Events）ウィンドウ制御に必要なアクセシビリティ権限挙動
  - 時計オーバーレイ（`ClockOverlayWidget`）の `QPainter` 円弧文字配置・回転角・マルチモニタ座標
  - 黒マスク（`BlackMaskWindow`）の最前面維持と 3 回連続失敗による自動クローズ
  - Remote モードの `/new_remote_id` 取得と `FlagDomeMode` 追従（実サーバ 8090/8091 連携）
- **未実装項目**：
  - 動作モード/GUI サイズ選択ダイアログ（`.dlg_selmode`：起動引数 `--mode` または設定タブで切替）
  - 全初期化進捗ダイアログ（`send_ssc_to_initialize_all` 進捗表示）
  - NaN / 接続エラー / Remote ID 上限超過の専用再試行ダイアログ（現在はログ出力で代替）
  - `Options` の `仮名` チェックボックス
  - `Reload` ボタンからの GUI 入力値同期（現在は `main/status` の `selectioninfo` 表示とステータスバー更新のみ）
  - `exec-args.txt` の読込互換
  - 辞書未登録ラベルの英語化（日本語のまま残ります）
- Media GUI の Host 時初期化でコピー元として参照するのは `<ioDirectory>/media/list_sky-image.txt` です。存在しない場合はコピーせずログに記録したうえで 8091 GET を試行します。
- `ISC Info Server` のポート番号や IO ディレクトリを設定画面で変更した場合は、アプリを再起動すると新しい値で待ち受けます。

## フェーズ計画

- **フェーズ1（完了）**：棚卸し対応付け、CMake + Qt 6 Widgets 骨格、ダークテーマと全 8 タブ・全パネル配置、`StellariumClient` 基盤、`ISC Info Server` 互換、`QSettings` 永続化、単体テスト、ドキュメント
- **フェーズ2（完了）**：Selection 系全コントロールの `.ssc` / `direct` 結線、`objects_*.txt` / `list_fov-circular.txt` 読込・動的ボタン生成、`selectioninfo` HTML 整形、直列コマンドキュー、`test_phase2_commands` 単体テスト追加
- **フェーズ3（完了）**：`date-gui.tcl`（日時変更・太陽/月/惑星時刻・PC 時刻・スケジューラフラグファイル管理・ユーザ時刻リスト）、`media-gui.tcl`（`list_sky-image.txt` 読込・Sky Image 表示/Solo/全Off/フォルダを開く）の同等実装、`test_phase3_commands` 単体テスト追加
- **フェーズ4（完了）**：`isc-scheduler` 相当、`isc-prepare` 相当、Remote モード詳細（`list_host.txt`・`/new_remote_id` 取得・`FlagDomeMode` 追従）、Dome モード固有処理（方角切替・`date-monitor`・`black-mask`・フルスクリーン制御）、Stellarium 起動/終了/ウィンドウ制御、編集ボタン・内蔵/外部エディタ連携、グリッド更新 4 本結線、待機/非常用終了メニュー、日英 UI 切替、`test_phase4_commands` 単体テスト追加
