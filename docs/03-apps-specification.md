# 03. 本プロジェクト各アプリの仕様

本書では、Interstellar Console（ISC）の各アプリ（Tcl/Tk 版、Mac ネイティブ版、Qt 版、Kindle ISC Remote、将来のモバイル版構想）の仕様、共通プロトコル（8090 / 8091 / リモート ID 1〜9 / 結果ファイル）、UI 共通仕様、および既知の制限を横断的にまとめる。

> **詳細の参照先**：全ボタン・全パネル単位の棚卸しは [../mac-native/INVENTORY.md](../mac-native/INVENTORY.md) および [../native-qt/INVENTORY.md](../native-qt/INVENTORY.md) を正本とする。

---

## 1. アプリ一覧

| 名称 | フォルダ | 技術 | 対応 OS | 役割 | 状態・フェーズ | 検証状態 |
| --- | --- | --- | --- | --- | --- | --- |
| **Tcl/Tk 版** | `reference/`（参照コピー。実配置は `interstellar-console-windows/`・`macos/`） | Tcl/Tk 8.6+（`wish` / `tclsh`） | Windows 10/11（64-bit）、macOS | 現行運用版の GUI・サーバ・スケジューラ・ランチャー一式 | 現行運用（上流 `VERSION.txt` `1.4g`） | Windows 運用中、macOS 実機で起動確認済み（出典：ルート `README.md`）。個別 API の 25.4 実機網羅は未実施 |
| **Mac ネイティブ版** | [../mac-native/](../mac-native/README.md) | Swift 5.9+ / SwiftUI / AppKit / Network（SwiftPM、外部依存なし） | macOS 14+（Apple Silicon 既定、DMG は `--universal` 可） | Tcl 層の macOS ネイティブ再実装 | **フェーズ1**（棚卸し・骨格・8090/8091・設定永続化） | **コンパイル・実機通信とも未検証**（Linux で作成・静的レビュー） |
| **Qt 版** | [../native-qt/](../native-qt/README.md) | Qt 6.4+ Widgets / C++17 / CMake 3.21+（外部依存なし） | Windows（MSVC / MinGW）、macOS 12+、Linux（開発検証） | 単一コードベースのクロスプラットフォーム再実装 | **フェーズ1**（骨格・一部ボタン実結線・8090/8091・設定・Qt Test） | Linux ビルド・Qt Test 合格（出典：ルート `README.md`）。**Windows / macOS 実機ビルド・実機通信・パッケージ生成は未検証** |
| **Kindle ISC Remote** | 別リポジトリ `ehjivh/Kindle-ISC-Remote` | 未確認 | Kindle（詳細未確認） | 投影操作に絞った LAN リモートクライアント | 運用中・互換基準（8090 POST / 8091 GET / ID 1〜9） | 本資料群では仕様言及のみ |
| **モバイル版（構想）** | 未作成 | Qt 6（Android / iOS）または SwiftUI（iOS）候補 | Android / iOS | LAN 内の Host へ接続する Remote 専用クライアント | 将来フェーズ候補（未着手） | 未着手（[mobile-remote-memo.md](mobile-remote-memo.md)） |

---

## 2. Tcl/Tk 版（現行運用版）

### 2.1 構成ファイル（`reference/` 全 18 ファイル）

| ファイル | 規模 / 役割 |
| --- | --- |
| `misato-gui.tcl` | 6,581 行 / 94 proc。メイン GUI（上部バー、8 タブ・各パネル、`.ssc` 呼出、各種ダイアログ） |
| `date-gui.tcl` | 2,177 行 / 18 proc。日時表示・変更、惑星出/南中/没、PC 時刻、スケジューリング設定、ユーザ時刻プリセット |
| `media-gui.tcl` | 431 行 / 8 proc。`list_sky-image.txt` 読込、Sky Image 表示/非表示、Solo（1つだけ表示）、編集 |
| `iscserv.tcl` | 195 行。HTTP 8091 サーバ（`/`、`/new_remote_id`、IO ディレクトリ配信） |
| `exec_iscserv.tcl` | 23 行。既存 `tclsh` 停止後に `iscserv.tcl 8091` を起動 |
| `exec_isc.tcl` | 338 行。ランチャー（引数解析、`exec-args.txt` 読込、`config.ini` 準備、サーバ/スケジューラ/Stellarium/GUI 起動） |
| `isc-prepare.tcl` | 294 行。`config.ini` 確認・追記（RemoteControl・言語・スカイカルチャ・v25 未満軌道色）と `stellarium_version.isc.txt` 書出 |
| `isc-scheduler.tcl` | 115 行。フラグファイル監視（0.25 秒周期）と `updateLightMoonPollution.ssc` / `setSolarSystem.ssc` 実行 |
| `system-proc.tcl` | 284 行。URL 定数（8090 / 8091）、OS 判定、Stellarium パス/IO パス、プロセス終了、ウィンドウ制御 |
| `base-proc.tcl` | 344 行。CRLF/LF 変換 I/O、簡易 HTTP GET/POST、`selectioninfo` 取得・HTML→テキスト整形 |
| `local-config.tcl` | 468 行。言語辞書読込、フォント、配色、Normal/Large スケーリング、ボタンラッパー |
| `isc-proc.tcl` | 500 行。スプラッシュ名、`isc_dialog`、内蔵テキストエディタ |
| `date-monitor.tcl` | 761 行。ドーム/FHD 向け時計オーバーレイ表示 |
| `black-mask.tcl` | 141 行。指定座標の最前面黒マスクウィンドウ（Stellarium 監視付） |
| `splash.tcl` | 113 行。旧スプラッシュ表示（Ver.1.4 以降は `isc_dialog` へ統合され未使用） |
| `create_star-labels_csv.tcl` | 90 行。開発用 CSV 出力（多言語天体名ダンプ） |
| `transl.ja.tcl` / `transl.en.tcl` | 各約 372 行。日本語・英語 UI 文字列辞書 |

### 2.2 ランチャー 4 種と補助引数

`exec_isc.tcl` はコマンドライン引数と `exec-args.txt` を結合して解釈する。

- 4 モード：`-navi`（Navigator）、`-dome`（Dome）、`-gui-only -rescue`（GUI Rescue）、`misato-gui.tcl` の `-host` なし起動（Remote）。詳細は [01-overview-and-architecture.md](01-overview-and-architecture.md) 第4節。
- 補助引数：`-kill`（全プロセス停止）、`-no-fullscreen`（Dome 時のフルスクリーン無効＋最大化）、`-black-mask w,h,x,y`（黒マスク表示）、`-lang ja|en`（`isc-lang.txt` 連携）。

### 2.3 `date-gui` / `media-gui` / `iscserv` / スケジューラ

- **`date-gui.tcl` のパネル構成（6 ブロック）**：

| ブロック | 主な要素・操作 | 主な `.ssc` / データファイル |
| --- | --- | --- |
| `Date Time Info` | スクリーン日時、場所、UTC、太陽（出/没）、天文薄明（始/終）、月（月齢/出/没） | `_tmp_SunMoonTime.isc.txt`, `_tmp_MoonTime.isc.txt`, `getMoonTime.ssc`, `getSunPlanetsTime.ssc` |
| `Set Date Time` | `即送信`、`SEND`、`取消`、年4桁〜秒2桁の各 `+`/`-` ボタン | `core.setDate`（＋関連 `update*.ssc`） |
| `Planets Rise/Transit/Set` | コンパクト表示（`詳`）／詳細表示（水〜海の出/南中/没） | `_tmp_SunPlanetsTime.isc.txt`, `_tmp_count_sunplanets_info.isc.txt` |
| `PC Info` | PC 日付時刻表示、日付 `SET`、時刻 `SET` | `core.setDate` |
| `Scheduling` | `薄明/月明/光害を制御`、`朝薄明で太陽系ON` チェックボックス | `flag_light_moon_pollution`, `flag_astronomical_dawn` |
| `List of User's Time` | `編集`、`本日日付も送信`、時刻プリセットボタン群 | `list_start-time.txt` |

- **`media-gui.tcl` のパネル構成**：

| ブロック | 主な要素・操作 | 主な API / ファイル |
| --- | --- | --- |
| `Sky Image` | `画像選択`、`1つだけ表示`（Solo）、`全Off`、`編集`（Host 時）、画像チェックリスト | `GET http://localhost:8091/list_sky-image.txt`, `core.loadSkyImage` / `removeSkyImage` |
| Host 時初期化・下部欄 | `media/list_sky-image.txt` の IO ディレクトリコピー、`Log`、`フォルダを開く`（Host 時） | OS ファイルマネージャ |

- **`iscserv.tcl`**：`8091` で待受け。起動時に `isc_remote/1`〜`9` を作成・掃除し、非 GET は `501 Not Implemented Error`、ファイルはバイナリ透過＋`\n` 出力で配信する。
- **`isc-scheduler.tcl`**：`_tmp_isc-scheduler_pid.isc.txt` で多重起動を防止し、ループ内で 250 ms 待機を 2 回挟みつつ `flag_light_moon_pollution` と `flag_astronomical_dawn` の有無を監視して 8090 へ `scripts/run` を送る。

### 2.4 Windows / macOS 両対応の要点（`system-proc.tcl`）

| 項目 | Windows | macOS |
| --- | --- | --- |
| Stellarium 実行ファイル | `C:/Program Files/Stellarium/stellarium.exe` | `/Applications/Stellarium.app/Contents/MacOS/stellarium` |
| Stellarium IO ディレクトリ | `%HOMEDRIVE%%HOMEPATH%/AppData/Roaming/Stellarium` | `$HOME/Library/Application Support/Stellarium` |
| プロセス終了 | `taskkill /F /im <name>.exe` | `pgrep -if` + `kill -9`（自 PID / `exclude_pid` 除外） |
| バックグラウンド起動 | `cmd.exe /c start /min tclsh.exe -encoding utf-8 ...` | `tclsh -encoding utf-8 ... > /dev/null 2>&1 &` |
| ファイルマネージャ | `explorer.exe` | `open` |
| ウィンドウ制御（最大化/最小化/復帰） | `powershell.exe ... -File show_window.ps1` | `osascript`（System Events。**アクセシビリティ権限**が必要） |

> **参照元**：`reference/system-proc.tcl`、`reference/exec_isc.tcl`、`reference/isc-prepare.tcl`、`reference/isc-scheduler.tcl`、`reference/iscserv.tcl`、`INVENTORY.md`。

---

## 3. Mac ネイティブ版（`../mac-native/`）

- **技術選定**：Swift 5.9 以上、SwiftUI（必要に応じて AppKit 併用）、Swift Package Manager（`Package.swift`、Xcode プロジェクトは生成しない）。
- **対応 OS / 依存**：macOS 14（Sonoma）以降、Apple Silicon（`arm64` 既定、`--universal` で `arm64` + `x86_64` 可）。外部依存なし（`Foundation` / `SwiftUI` / `AppKit` / `Combine` / `Network` / `Darwin` のみ）。
- **Bundle Identifier**：既定 `jp.misato.interstellar-console`（`--bundle-id` / `BUNDLE_IDENTIFIER` で上書き可）。
- **設定永続化**：`SettingsStore` で `~/Library/Application Support/Stellarium/isc-mac-native/settings.json` へ保存（既存 `config.ini` / `initialSettings.isc.txt` と非衝突）。

### フェーズ1の実装範囲と未対応

| 区分 | 内容 |
| --- | --- |
| **実装済み** | 全18ファイル・全パネル棚卸し正本（[../mac-native/INVENTORY.md](../mac-native/INVENTORY.md)）、ダークテーマ、上部バー・8タブ・全パネル配置骨格、下部バー（`Clr` / `Date` / `Doc` / `EXEC`、URL 誤送信ガード付）、`StellariumClient`（8090 の 3 エンドポイント）、`ISCInfoServer`（8091 互換・`..` 防御・IPv4-mapped 正規化）、JSON 永続化、`--mode navi\|dome\|gui\|remote` 切替、`Object Info`（`main/status` 生 JSON 表示＋コピー）、`date-gui` / `media-gui` スタブシート |
| **未対応（フェーズ2）** | `General` / `Constellation` / 季節別 4 種 / `Solar System` / `Objects` / `Grid Lines` / `Configuration` の各ボタン結線、`objects_*.txt` 読込、`selectioninfo` HTML→プレーンテキスト整形 |
| **未対応（フェーズ3）** | `date-gui.tcl` / `media-gui.tcl` 同等実装（日時変更、惑星出入、ユーザ時刻、`list_sky-image.txt` 読込・Sky Image 表示/Solo） |
| **未対応（フェーズ4）** | `isc-prepare`、`isc-scheduler`、`date-monitor`、`black-mask`、Stellarium 起動終了制御、`終` ボタン待機メニュー、Remote 接続先選択ダイアログ・ID 自動取得・ホスト追従、Dome 固有処理、日英 String Catalog 化 |

> **参照元**：`mac-native-ref/README.md`、`mac-native-ref/SPEC.md`、`mac-native-ref/INVENTORY.md`。

---

## 4. Qt 版（`../native-qt/`）

- **技術選定**：Qt 6.4 以上 Widgets（C++17 + CMake 3.21+）。使用モジュールは `Widgets` / `Network` / `Test` のみ。QML・サードパーティ依存なし。
- **不採用候補との比較要点**（`native-qt/SPEC.md`）：Tauri（Web/Node 依存と高密度 UI の二重化）、Avalonia（.NET ランタイム同梱・Qt 文化圏との乖離）、SwiftUI + WinUI 3（コードベース二重化）を退け、Stellarium 本体と整合する Qt 6 Widgets を採用。
- **レイヤー構成**：`src/core/`（`LaunchMode`, `AppSettingsStore`）、`src/network/`（`StellariumClient`：非同期 HTTP、5 秒タイムアウト、純粋関数エンコード、複数命令のキュー順序送信）、`src/server/`（`IscInfoServer`：`QTcpServer`、起動時 `isc_remote/1..9` 掃除、IPv4-mapped 正規化、`..` 拒否）、`src/ui/`（`Theme`, `MainWindow`, 各パネル）、`tests/`（Qt Test 4 スイート：`test_stellarium_client` / `test_isc_info_server` / `test_launch_mode` / `test_mainwindow_smoke`）。
- **設定永続化**：`QSettings("MisatoObservatory", "InterstellarConsole")`。IO ディレクトリ既定値は `<QStandardPaths::AppDataLocation>/isc_io`（MSIX の読み取り専用インストール先への書き込みを回避するため実行ファイル隣には書かない。設定タブで任意パスへ変更可能。ポート・IO ディレクトリ変更は再起動後に反映）。

### 4.1 フェーズ1の実装範囲と実結線ボタン

| 区分 | 実結線済み・動作する項目 |
| --- | --- |
| 上部 `GUI` バー | `Reload`（`GET /api/main/status` 実行、日時・場所・選択天体名を `Object Info` とステータスバーに表示）、`終`（Remote 時非表示） |
| `General` パネル | 方角 `ON` / `Off`（`setCardinal.ssc` / `unsetCardinal.ssc`） |
| `Constellation` パネル | 星座名称 `ON` / `Off`（`ConstellationMgr.setFlagLabels`）、星座線 `ON` / `Off`（`ConstellationMgr.setFlagLines`）、星座絵 `Off` / `1`〜`5`（`ConstellationMgr.setFlagArt` / `setArtIntensity(0.1〜0.5)`） |
| `Grid Lines` パネル | 座標線 表示 `ON` / `Off`（`setFlagGridLines.ssc` / `unsetFlagGridLines.ssc`） |
| `Object Info` パネル | `Reload`（簡易タグ除去して表示）、`クリップボードへコピー`（`QClipboard`） |
| `Configuration` パネル | 接続先 Host / Port / Script Dir、Info Server Port / IO Directory、起動モード、Large GUI、`設定を保存・適用` |
| 下部バー | `Clr`、`EXEC`（末尾 `.ssc` → `scripts/run`、その他 1 行 → `scripts/direct`、複数行拒否）、`Lang` / `外部Editor`（設定保存のみ） |
| 内蔵サーバ | `IscInfoServer`（Host モードで自動起動。競合時はログ警告を出してアプリ本体は継続） |

- **未結線ボタンの扱い**：上記以外のボタンは UI 骨格として配置済みで、押下するとログ欄に「`未結線（フェーズ2）: ...`」と出力する。

### 4.2 フェーズ計画（フェーズ 2〜4）

- **フェーズ2**：全 Selection コントロールの `.ssc` / `direct` 全面結線、`objects_*.txt` 読込、`selectioninfo` HTML 整形強化
- **フェーズ3**：`date-gui.tcl` / `media-gui.tcl` 同等実装
- **フェーズ4**：`isc-scheduler` / `isc-prepare` / `date-monitor` / `black-mask` / Stellarium 起動終了制御、Remote 詳細（`list_host.txt`・ID 取得・追従）、Dome 詳細、日英切替（Qt Linguist `.ts`/`.qm`）、仕上げ

> **参照元**：`native-qt/README.md`、`native-qt/SPEC.md`、`native-qt/INVENTORY.md`、`native-qt/CMakeLists.txt`、`native-qt/src/core/AppSettings.cpp`。

---

## 5. 共通プロトコル仕様

### 5.1 HTTP 8090（Stellarium Remote Control）の 3 エンドポイント

| エンドポイント | メソッド | パラメータ | 用途・備考 |
| --- | --- | --- | --- |
| `/api/main/status` | `GET` | なし | 現在の時刻・場所・`selectioninfo`・`view.fov` を JSON 取得 |
| `/api/scripts/run` | `POST` | `id=<scriptDir>/<file>.ssc` | 配置済みスクリプトを実行（既定 `scriptDir` は `interstellar-console`） |
| `/api/scripts/direct` | `POST` | `code=<1行コード>` | 動的 1 行コードを実行。**複数行（`\n` / `\r`）はクラッシュ防止のためネイティブ版で送信拒否** |

**`form-urlencoded` 化の注意**：
- Tcl/Tk 版（`reference/base-proc.tcl`）は `Content-Type` を付けずに生ボディを送り、`direct` 送出時に空白を `~`、引用符を `'` に代替符号化する方式（`sskb-ref/docs__06-field-reference-interstellar-console.md`）。
- Mac ネイティブ版・Qt 版はいずれも `Content-Type: application/x-www-form-urlencoded; charset=utf-8` を付与し、パーセントエンコードして送信する（`+`、`&`、日本語を含む式の破損防止。Qt 版は `QUrl::toPercentEncoding` 使用）。実機 Stellarium（v24 / v25 以降）での応答確認はフェーズ2で検証予定である。

### 5.2 HTTP 8091（ISC Info Server）互換仕様

| リクエスト | 応答ステータス・本文 | 互換上の詳細 |
| --- | --- | --- |
| `GET /` | `200 OK` / `ok\r\n` | 疎通確認（起動待機ポーリング用） |
| `GET /new_remote_id` | `200 OK` / `<1..9>\n` | `isc_remote/1`〜`9` にクライアント IP を記録して排他割当。同一 IP なら既存 ID を返す。ネイティブ版は IPv4-mapped IPv6（`::ffff:x.x.x.x`）を IPv4 に正規化して比較する |
| `GET /<path>` | `200 OK` / ファイル内容（不在時 `404`） | IO ディレクトリ配下のファイルを配信。Tcl 版は `text/plain` 固定・CRLF→LF 変換。Qt 版は拡張子に応じ `text/plain` / `application/json` / `text/html`（UTF-8）を返す。ネイティブ版は `..` やバックスラッシュを含むパスを `404` で拒否 |
| 非 `GET` | `501 Not Implemented` | Tcl 版は `501 Not Implemented Error` |

### 5.3 リモート ID（1〜9）・結果ファイル・共有 `.ssc`

- **リモート ID**：Host が `0`、Remote クライアントが `/new_remote_id` で取得した `1`〜`9`。各端末は `getCurrentSettings_<id>.ssc` を実行し、`_tmp_currentSettings_<id>.isc.txt` へ書き出すことで競合を避ける。
- **スロット解放の注意**：Tcl 版・ネイティブ版とも `isc_remote/1`〜`9` は Info Server 起動時に掃除する仕組みであり、クライアント切断時の自動解放は持たない（上限枯渇時の手動リセットは未決事項）。
- **主な結果・設定ファイル**（IO ディレクトリ直下）：
  - 状態・結果：`stellarium_version.isc.txt`、`initialSettings.isc.txt`、`_tmp_currentSettings_0..9.isc.txt`、`_tmp_currentMinFps.isc.txt`、`_tmp_starLabels.isc.txt`、`_tmp_SunMoonTime.isc.txt`、`_tmp_MoonTime.isc.txt`、`_tmp_SunPlanetsTime.isc.txt`、`_tmp_count_moon_info.isc.txt`、`_tmp_count_sunplanets_info.isc.txt`、`remote_id.isc.txt`
  - PID・フラグ：`_tmp_date-monitor_pid.isc.txt`、`_tmp_isc-scheduler_pid.isc.txt`、`flag_light_moon_pollution`、`flag_astronomical_dawn`、`isc_remote/1`〜`9`
  - ユーザリスト：`list_host.txt`、`list_sky-image.txt`、`list_fov-circular.txt`、`list_start-time.txt`、`objects_spring/summer/autumn/winter/etc1/etc2.txt`、`date-monitor_conf.txt`、`exec-args.txt`、`isc-lang.txt`
- **共有 `.ssc`（64 種）カテゴリ別一覧**（完全なリストは [../native-qt/INVENTORY.md](../native-qt/INVENTORY.md) 第8節）：

| カテゴリ | 件数 | 主なスクリプト |
| --- | --- | --- |
| 初期設定・環境 | 8 | `localConfig.ssc`, `localInitLocation/MoonScale/Settings/SunScale/View.ssc`, `set/unsetFlagDomeMode.ssc` |
| 状態取得 | 6（＋`_1`〜`_9`） | `getCurrentMinFps.ssc`, `getCurrentSettings.ssc`, `getCurrentSettings_0.ssc`（＋Remote 用）, `getMoonTime.ssc`, `getSunPlanetsTime.ssc`, `remote_id.ssc` |
| ラベル・方角・光害 | 9 | `createStarLabels.ssc`, `set/unset/updateCardinal.ssc`, `setCardinalWithRuby.ssc`, `set/unsetLightPollution.ssc`, `updateLightMoonPollution.ssc`, `setLandscape.ssc` |
| 星座・太陽系・軌道 | 25 | `setConstellationAll/EclipticConstellationAll/unsetConstellationAll.ssc`, `set/unsetSolarSystem.ssc`, `initPlanetaryOrbits.ssc`, `set*Orbit.ssc`（水〜海・月）, `set/unset/updateEarthOrbit*.ssc`, `setMoonScale1x/SunScale1x.ssc` 他 |
| 座標線・日周運動・DSO | 10 | `set/unsetFlagGridLines.ssc`, `set/unset/updateEclipticDateLabels.ssc`, `set/unset/updateSunDiurnalMotion.ssc`, `set/unsetDSOImages.ssc` |
| DSO ズーム | 10 | `moveZoomToSelectedFov32/16/8/4/2/1/0.3/0.1/0.03/0.01.ssc` |

### 5.4 実装別 8090 / 8091 互換比較

| 観点 | Tcl/Tk 版 | Mac ネイティブ版 | Qt 版 |
| --- | --- | --- | --- |
| HTTP 8090 クライアント | `socket` 自前実装（`base-proc.tcl`） | `URLSession`（`async/await`） | `QNetworkAccessManager`（5秒タイムアウト、キュー順序送信） |
| POST `Content-Type` / エンコード | 無し（生ボディ、`~`/`'` 符号化） | `application/x-www-form-urlencoded; charset=utf-8`＋パーセントエンコード | 同左（`QUrl::toPercentEncoding`） |
| `direct` 複数行送信 | 注記で警告 | 送信前に拒否 | 送信前に拒否 |
| HTTP 8091 サーバ実装 | 別プロセス `iscserv.tcl` | 内蔵 `ISCInfoServer`（`Network.framework`） | 内蔵 `IscInfoServer`（`QTcpServer`） |
| IPv4-mapped IPv6 正規化 | なし | あり（`::ffff:x.x.x.x` → IPv4） | あり（`toIPv4Address`） |
| パストラバーサル防御 | なし（`$server_root$fname` 連結） | あり（`standardizedFileURL` で `404`） | あり（デコード前後 `..`/`\` 検査＋`canonicalFilePath` で `404`） |
| 配信 `Content-Type` | `text/plain` 固定 | `text/plain` 等＋`Content-Length` | 拡張子に応じ `text/plain` / `application/json` / `text/html`（UTF-8） |
| 設定保存先 | `initialSettings.isc.txt` 等へ分散 | `~/Library/Application Support/Stellarium/isc-mac-native/settings.json` | `QSettings("MisatoObservatory", "InterstellarConsole")` |

> **参照元**：`reference/iscserv.tcl`、`reference/base-proc.tcl`、`native-qt/src/network/StellariumClient.cpp`、`native-qt/src/server/IscInfoServer.cpp`、`INVENTORY.md`、`native-qt/INVENTORY.md`。

---

## 6. UI 共通仕様

### 6.1 8 タブ構成（`Selection`）

上部バーは左に `GUI` 枠（`終`〔Host のみ〕・`日時`・`Media`・`Reload`）、右に `Selection` の 8 タブボタン列を配置し、下部バーに `Log / Send or Exec an SSC`（`Clr`・`Date`・`Doc`・入力欄・`EXEC`）と `Options`（`Lang`・`仮名`・`外部Editor`）を配置する。

| タブ | 表示パネル構成（labelframe / `QGroupBox`） |
| --- | --- |
| `一般` | `General`、`Constellation`、`Solar System`、`Grid Lines` |
| `星座 春` | `General`、`Constellation`、`Spring Constel.`（13星座）、`Spring Asterism/Stars`（7アステリズム・9星） |
| `星座 夏` | `General`、`Constellation`、`Summer Constel.`（13星座）、`Summer Asterism/Stars`（7アステリズム・6星） |
| `星座 秋` | `General`、`Constellation`、`Autumn Constel.`（13星座）、`Autumn Asterism/Stars`（6アステリズム・5星） |
| `星座 冬` | `General`、`Constellation`、`Winter Constel.`（14星座）、`Winter Asterism/Stars`（5アステリズム・11星） |
| `天体` | `General`、`Objects`、`Objects 1`（春/夏/etc.1）、`Objects 2`（秋/冬/etc.2） |
| `情報` | `Objects`、`Object Info` |
| `設定` | `General`、`Solar System`、`Grid Lines`、`Configuration`（＋ネイティブ版の接続設定） |

### 6.2 ダークテーマ配色実測値（`local-config.tcl` / `misato-gui.tcl`）

| 用途 | カラー値 |
| --- | --- |
| ウィンドウ / パネル背景 | `#000000` |
| 通常ラベル文字 | `#ff5050` |
| 通常ボタン背景 / 文字 | `#383838` / `#ff6060` |
| 選択中タブ背景 / 文字 | `#d08000` / `#000000` |
| 終了（`終`）ボタン背景 / 文字 | `#701010` / `#ff9090` |
| `Reload` ボタン背景 | `#203060` |
| サブ見出し背景 / 文字 | `#501010` / `#ff7070` |
| 反転ラベル背景 / 文字（Mac 版定義） | `#d05050` / `#000000` |
| 入力欄背景 / 文字 / キャレット | `#303030` / `#ffe000` / `#00ff00` |
| テキスト領域文字 | `#ff7030` |
| チェックボックス選択色 | `#e0a000` |
| フォーカス枠 | `#9a3030` |
| グループ枠 | 枠線 2px ＋ タイトル文字列 |

### 6.3 Large GUI

- Tcl/Tk 版では通常サイズ `SZ10`〜`SZ12` と拡大サイズ `SZ14`〜`SZ20` を切り替える（Dome / Remote モードで Large GUI 既定）。
- Mac ネイティブ版（`AppSettings.useLargeGUI`：フェーズ1は骨格）および Qt 版（`AppSettingsData::largeGui`：QSS フォント切替実装済み）とも設定永続化に対応する。

---

## 7. モバイル版構想（要約）

Android / iOS 向けの検討結果は [mobile-remote-memo.md](mobile-remote-memo.md) を正本とする。要点のみ以下に示す。

- デスクトップ版そのままの移植ではなく、**LAN 内 Host に接続する Remote 専用クライアント**とする（Stellarium 本体不在・iOS のバックグラウンドサーバ制約・タッチ操作適性のため）。
- 画面構成とプロトコルは **Kindle ISC Remote**（一般／星座 春夏秋冬／天体／設定、8090 POST・8091 GET、リモート ID 1〜9）を土台とする。
- 候補経路は **Android 先行**（Qt コード流用率が高く APK 直接配布が軽い）と **iOS 先行**（iPad 用に SwiftUI 流用、ただし App Store の LGPL 動的リンク制約や審査・署名負担に留意）。着手時期・先行 OS は未決定。

---

## 8. 既知の制限と未検証事項（アプリ別）

| 対象 | 既知の制限 / 未検証事項 |
| --- | --- |
| **Tcl/Tk 版** | ・`stellarium_version.isc.txt` が無いと GUI 単体起動時に終了する<br>・`isc_remote/1`〜`9` の切断時自動解放が無い<br>・`iscserv.tcl` はパストラバーサル防御を持たない<br>・macOS での `osascript` ウィンドウ制御にはアクセシビリティ権限が必要<br>・上流の `show_blackhole_image.ssc` は v25.4 で不在と確定した `core.getTextureManager` / `core.setFov` を使用（要書き換え）<br>・macOS 実機で起動確認済みだが、個別 API の 25.4 実機確認は未網羅 |
| **Mac ネイティブ版** | ・Linux で作成のため、macOS 上での `swift build` / `swift run` / DMG 生成 / 実機 Stellarium 通信が**未検証**<br>・アプリアイコン（`.icns`）未同梱<br>・フェーズ 2〜4（ボタン結線、`date-gui`、`media-gui`、スケジューラ、`isc-prepare`、時計・黒マスク、Remote ダイアログ・ID 自動取得、Dome 詳細、日英切替）が未実装<br>・`localConfig.ssc` からの `stellarium_script_dir` 自動取得が未実装 |
| **Qt 版** | ・Windows / macOS 実機ビルド、`windeployqt` / `macdeployqt` 展開、NSIS / MSIX / DMG 生成、自己署名証明書運用、MSIX インストール、GitHub Actions 実行が**未検証**<br>・実機 Stellarium との HTTP 通信が**未検証**（単体テストのみ）<br>・実結線済みボタン以外、およびフェーズ 2〜4 機能が未実装<br>・MSIX 用必須アイコン PNG 3 種が未配置<br>・Info Server ポート／IO ディレクトリの変更はアプリ再起動が必要 |
| **共通プロトコル** | ・ネイティブ版の `form-urlencoded` + UTF-8 パーセントエンコード送信の実機 Stellarium 応答は未検証<br>・`scripts/direct` の複数行・制御構文によるクラッシュ注記の v25.4 実機再現性は未確認 |
