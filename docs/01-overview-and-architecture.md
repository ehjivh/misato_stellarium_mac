# 01. 全体像とアーキテクチャ

本書では、Stellarium 本家、Stellarium Scripting Knowledge Base（SSKB）、Interstellar Console（ISC）の各アプリ（Tcl/Tk 版・Mac ネイティブ版・Qt 版）、Kindle ISC Remote、および将来のモバイル版の全体関係、通信経路、起動モード4種、検証状態の考え方を整理する。

---

## 1. システム全体像と関係図

ISC は Stellarium 本体を直接改造せず、Remote Control プラグイン（HTTP 8090）、共有スクリプト（`.ssc` / `.inc`）、および ISC Info Server（HTTP 8091）を介して外部から投影を運用する構成をとる。

Host マシンでは Tcl/Tk 版・Mac ネイティブ版・Qt 版の **いずれか 1 つ** を起動して運用する（ポート 8091 の競合を避けるため、Host モードでの同時起動は行わない）。

```text
+-------------------------------------------------------------------+
| 設計・検証時の参照（実行時依存なし）                               |
|  SSKB (ehjivh/-Stellarium-Scripting-Knowledge-Base)               |
|   - Stellarium 25.4 API 索引（36オブジェクト / 1,724件）          |
|   - allowlist（87件）/ verification.json / Remote Control 調査    |
+-------------------------------------------------------------------+
                 | (API 確認・スクリプト検査・仕様根拠)
                 v
+-------------------------------------------------------------------+
| Host PC（Windows / macOS、閉じた LAN 内または localhost）          |
|                                                                   |
|  +---------------------------+     +---------------------------+  |
|  | Host ISC アプリ（択一）    |     | Stellarium 25.4           |  |
|  |  - Tcl/Tk 版（現行運用）   |     |  - RemoteControl (8090)   |  |
|  |  - Mac ネイティブ版        |---->|    GET  /api/main/status  |  |
|  |    (SwiftUI, macOS 14+)   |8090 |    POST /api/scripts/run  |  |
|  |  - Qt 版 (Qt 6 Widgets,   |     |    POST /api/scripts/direct| |
|  |    Windows / macOS)       |     |                           |  |
|  |                           |     |  scripts/                 |  |
|  |  内蔵または別プロセス       |     |   interstellar-console/   |  |
|  |  ISC Info Server (8091)   |<----|   (*.ssc / *.inc 共有)    |  |
|  |   GET /                   | IO  |                           |  |
|  |   GET /new_remote_id      | Dir |  core.output +            |  |
|  |   GET /<path>             |     |  core.saveOutputAs        |  |
|  +---------------------------+     +---------------------------+  |
|          ^          ^                 ^                           |
|          | 8091     |                 | (状態ファイル/フラグ)       |
|          | (GET)    |                 v                           |
|          |          |       [IO ディレクトリ]                      |
|          |          |        _tmp_*.isc.txt / isc_remote/1..9     |
|          |          |        flag_light_moon_pollution 等         |
+----------+----------+---------------------------------------------+
           |          |
           | LAN (HTTP 8091 GET / HTTP 8090 POST)
           v
+-------------------------------------------------------------------+
| Remote クライアント（複数可・最大 ID 1〜9、Host 機能なし）         |
|  - ISC 各アプリの Remote モード（--mode remote / -host なし）      |
|  - Kindle ISC Remote（既存・操作項目を絞った画面構成）             |
|  - 将来のモバイル版（Android / iOS、Remote 専用構想）              |
+-------------------------------------------------------------------+
```

出典：`reference/exec_isc.tcl`（冒頭ブロック図）、`mac-native-ref/SPEC.md`、`native-qt/SPEC.md`、`memo-push/docs/mobile-remote-memo.md`、`sskb-ref/README.md`。

---

## 2. コンポーネントの責務分担

| コンポーネント | 主な責務 | 持たない責務・境界 |
| --- | --- | --- |
| **Stellarium 本家（25.4）** | 天文シミュレーション描画、`.ssc` / `.inc` スクリプト実行、Remote Control HTTP API（8090）提供、結果ファイル出力 | ISC 固有の UI、リモート ID 管理、複数アプリのスケジューリング |
| **SSKB** | Stellarium 25.4 の公式 API 抽出・静的検査・実機検証台帳管理、Remote Control・設定・CLI・データ形式・プラグインの正本ドキュメント | 実行時の通信・制御（ISC 稼働時に SSKB へのアクセスは不要） |
| **ISC Tcl/Tk 版** | 現行運用版の GUI（`misato-gui.tcl` / `date-gui.tcl` / `media-gui.tcl`）、`iscserv.tcl`（8091）、`isc-prepare.tcl`、`isc-scheduler.tcl`、時計オーバーレイ・黒マスク、Stellarium 起動終了制御 | Stellarium 本体の描画ロジック、`.ssc` の再実装 |
| **ISC Mac ネイティブ版** | macOS 14+ 向け SwiftUI による Tcl 層の置き換え。フェーズ1は骨格・ダークテーマ・8090 クライアント・8091 内蔵サーバ・JSON 設定永続化 | 既存 `.ssc` / `.inc` の仕様変更（共有のまま利用） |
| **ISC Qt 版** | Windows / macOS 両対応の Qt 6 Widgets / C++17 単一コードベースによる Tcl 層の置き換え。フェーズ1は骨格・一部ボタン実結線・8090/8091・`QSettings`・Qt Test | 既存 `.ssc` / `.inc` の仕様変更（共有のまま利用） |
| **Kindle ISC Remote** | 投影中に使う操作へ絞った LAN リモート操作（一般／星座 春夏秋冬／天体／設定、8090 POST・8091 GET、リモート ID 1〜9。別リポジトリ `ehjivh/Kindle-ISC-Remote`） | 8091 サーバ常駐、スケジューラ、ドーム制御 |
| **将来のモバイル版** | LAN 内の Host へ接続する Android / iOS 向け Remote 専用クライアント（[mobile-remote-memo.md](mobile-remote-memo.md)） | Host 機能全般（Stellarium 本体なし・iOS バックグラウンド制限のため） |

---

## 3. 通信経路とデータ受け渡し（4経路）

ISC の運用は以下の 4 つの経路で構成される。詳細は [02-stellarium-upstream.md](02-stellarium-upstream.md) および [03-apps-specification.md](03-apps-specification.md) を参照。

### 3.1 HTTP 8090：Stellarium Remote Control

ISC（Host・Remote とも）から Stellarium へ操作を送る主経路である。ISC が使うのは次の 3 エンドポイントである。

| 経路 | 用途 | 制約・注意点 |
| --- | --- | --- |
| `GET /api/main/status` | 状態取得（時刻・場所・`selectioninfo`・視野角 `view.fov`） | 大きなスクリーンショット書き出し中等はメインスレッド占有により一時無応答になる事例あり |
| `POST /api/scripts/run` | 配置済み `.ssc` の実行（`id=<scriptDir>/<file>.ssc`） | 制御構文や複数行処理はこちらに置く。応答 `ok` は投入完了のみを示し、終了は保証しない |
| `POST /api/scripts/direct` | 動的 1 行コード送出（`code=<1行>`） | 複数行や `for` 等の制御構文でクラッシュするとの ISC 注記あり（25.4 再現性未確認）。ネイティブ版は送信前に複数行を拒否する |

> **セキュリティ注意**：Remote Control は平文 HTTP のみで TLS を持たず、既定では認証も無効である（`sskb-ref/docs__09-remote-control-api.md`）。運用は **`localhost` または閉じた LAN 内** に限定する。

### 3.2 HTTP 8091：ISC Info Server

Stellarium のスクリプトが出力した結果ファイルやユーザー設定リストを、HTTP 経由で GUI や Remote クライアントへ配信し、リモートコンソール用の排他 ID（1〜9）を割り当てる軽量 HTTP サーバである。

- Tcl/Tk 版：`iscserv.tcl`（`exec_iscserv.tcl` から別プロセス `tclsh` で起動）
- Mac ネイティブ版：`ISCInfoServer`（`Network.framework`、Host モードでアプリ内蔵起動）
- Qt 版：`IscInfoServer`（`QTcpServer`、Host モードでアプリ内蔵起動）

| エンドポイント | 動作 |
| --- | --- |
| `GET /` | `ok\r\n` を返す（疎通確認） |
| `GET /new_remote_id` | クライアント IP 単位で `isc_remote/1`〜`9` を排他割当し、ID 番号を返す |
| `GET /<path>` | IO ディレクトリ内のファイルを配信（ネイティブ版は `..` 等のトラバーサルを `404` で拒否） |
| 非 `GET` メソッド | `501` を返す |

### 3.3 共有 `.ssc` / `.inc` スクリプト層

Mac ネイティブ版および Qt 版は、Tcl 層の GUI・周辺プロセスのみを置き換え、Stellarium 側で実行される `.ssc` / `.inc` スクリプトは既存仕様のまま共有利用する（`mac-native-ref/SPEC.md`、`native-qt/SPEC.md`）。

スクリプト件数は参照資料により集計対象が異なるため、出典ごとに区別して記す。

| 件数 | 内訳・対象 | 出典 |
| --- | --- | --- |
| **85 件** | 上流リポジトリ `ehjivh/interstellar-console` 直下の `.ssc` 79 ファイル＋`.inc` 6 ファイル（2026-11-14 調査） | `sskb-ref/docs__06-field-reference-interstellar-console.md` |
| **87 件** | Mac ネイティブ版仕様書に記載の共有 `.ssc` / `.inc` 件数（差分の内訳は参照資料に記載がなく未確認） | `SPEC.md`、`mac-native-ref/SPEC.md` |
| **64 種** | `reference/` の Tcl ファイル群から実際に参照されている `.ssc` 名（サンプル `foo.ssc` を除く） | `INVENTORY.md`、`native-qt/INVENTORY.md` |

### 3.4 結果ファイルとフラグファイルの受け渡し

Stellarium の Remote Control にはスクリプトの標準出力や終了コードを直接返す API が無い。そのため、次のファイルベース連携が定型になっている。

1. **状態・計算結果の返却**：`.ssc` スクリプト（`getCurrentSettings_<id>.ssc`、`createStarLabels.ssc`、`getMoonTime.ssc`、`getSunPlanetsTime.ssc` 等）が `core.output()` と `core.saveOutputAs()` で IO ディレクトリ直下へ `_tmp_*.isc.txt` を書き出し、GUI や Remote クライアントがローカルまたは 8091 経由で読む。
2. **スケジューラ制御（Tcl/Tk 版）**：`date-gui.tcl` 等が IO ディレクトリ直下のフラグファイル（`flag_light_moon_pollution` / `flag_astronomical_dawn`）を作成・削除し、バックグラウンドの `isc-scheduler.tcl` が 0.25 秒周期（250 ms 待機を2回挟むループ）で監視して `updateLightMoonPollution.ssc` や `setSolarSystem.ssc` を 8090 へ投入する（`reference/isc-scheduler.tcl`）。
3. **排他制御ファイル**：`/new_remote_id` が `isc_remote/1`〜`9` を作成して IP アドレスを記録する。Info Server 起動時にこれらを削除して初期化する（`reference/iscserv.tcl`）。

### 3.5 代表的な通信シーケンス（起動〜状態取得）

Host モード起動時と、Remote クライアントによる設定値取得の標準的な流れを示す（`reference/exec_isc.tcl`、`reference/iscserv.tcl`、`INVENTORY.md`）。

```text
[1] Host 起動シーケンス（Tcl/Tk 版 exec_isc.tcl の例）
  exec_isc.tcl
    |-- isc-prepare.tcl で config.ini 確認・追記 / stellarium_version.isc.txt 書出
    |-- iscserv.tcl 8091 をバックグラウンド起動
    |     `-- GET http://localhost:8091/ が "ok" を返すまで待機
    |-- isc-scheduler.tcl をバックグラウンド起動（フラグ監視開始）
    |-- Stellarium を起動
    |     `-- GET http://localhost:8090/api/main/status が 200 を返すまで待機
    `-- misato-gui.tcl -host (-navi|-dome|-) (-init|-) を起動

[2] Remote クライアントの接続と設定取得
  Remote アプリ / Kindle ISC Remote
    |-- (初回) GET  http://<host>:8091/new_remote_id        --> "<id>" (1..9)
    |-- POST http://<host>:8090/api/scripts/run             (id=interstellar-console/getCurrentSettings_<id>.ssc)
    |     `-- Stellarium 側が _tmp_currentSettings_<id>.isc.txt を IO Dir へ出力
    `-- GET  http://<host>:8091/_tmp_currentSettings_<id>.isc.txt  --> GUI に反映

[3] ネイティブ版（Mac ネイティブ / Qt）の起動差異
  - ISC Info Server (8091) を Host モード時にアプリ内蔵で自動起動する（独立プロセス不要）
  - Stellarium 本体の起動・終了管理および isc-prepare / isc-scheduler 相当はフェーズ4予定
```

---

## 4. 起動モード 4 種

Tcl/Tk 版ランチャー 4 種の運用形態を、ネイティブ版でも `--mode` 引数およびアプリ内モード切替で引き継ぐ。

| モード | Tcl 版の指定 | ネイティブ版 | Host / 非 Host | 8091 自動起動 | `終` ボタン | 画面・運用の主な差異 |
| --- | --- | --- | --- | --- | --- | --- |
| **Navigator** | `exec_isc.tcl -navi` → `misato-gui.tcl -host -navi -init` | `--mode navi` | Host | あり | 表示 | 通常ウィンドウ起動。General の視点欄が `VIEW`（北/東/南/西/↑、初/−/+/←/→/↓）。Normal GUI 既定 |
| **Dome** | `exec_isc.tcl -dome` → `misato-gui.tcl -host -dome -init` | `--mode dome` | Host | あり | 表示 | フルスクリーン起動対象（`-no-fullscreen` 可）。General が `方角切替（秒, ＜/＞, 0/90/180/270）`。時計（`date-monitor`）・黒マスク対象。Large GUI 既定 |
| **GUI (Rescue)** | `exec_isc.tcl -gui-only -rescue` → `misato-gui.tcl -host - -rescue` | `--mode gui`（Qt 版の既定値） | Host | あり（Tcl 版は既存 `iscserv` 維持・再起動なし） | 表示 | 既存 Stellarium への救済接続。Tcl 版は起動後に Navi / Dome 選択や全終了を表示する |
| **Remote** | `misato-gui.tcl`（`-host` なし） | `--mode remote` | 非 Host | なし | 非表示 | LAN 上の Host へ接続。`/new_remote_id` で ID（1〜9）を取得し `getCurrentSettings_<id>.ssc` を利用。編集・フォルダを開く操作を制限、Large GUI 既定 |

> **注記**：Mac ネイティブ版および Qt 版のフェーズ1では、モード切替・タイトル表示・`終` ボタン表示切替・`General` 画面の `VIEW`/`方角切替` 切替・8091 自動起動抑止までを実装済みである。Stellarium 起動制御、フルスクリーン制御、時計オーバーレイ、黒マスク、Remote 接続先選択ダイアログ、ID 自動取得・ホスト追従はフェーズ4予定である（`INVENTORY.md`、`native-qt/INVENTORY.md`）。

---

## 5. 検証状態の考え方

本プロジェクトでは「ドキュメントに書いてある」「ビルド・単体テストが通った」「実機 Stellarium で動作を確認した」を厳密に区別する。

### 5.1 SSKB の検証状態と 2 層利用モデル

SSKB では API ごとに次の検証状態を管理する（`sskb-ref/docs__00-mental-model.md`、`sskb-ref/README.md`）。

| 状態 | 意味 |
| --- | --- |
| `documented` | 公式ドキュメント・v25.4 ヘッダで存在を確認済み（実機動作の証明ではない） |
| `example-confirmed` | 公式同梱スクリプト等で使用例を確認済み |
| `runtime-verified` | 実機（Windows 上の Stellarium 25.4）で実行確認済み（台帳 `data/verification.json`） |
| `unverified` | 未確認。完成スクリプトに混入させない |

スクリプト生成時には次の **2 層モデル** を適用する（`sskb-ref/README.md`、`sskb-ref/llms.txt`）。

1. **第 1 層（原則）**：`data/allowlist.json` に登録された API（**87 件**）のみを使い、`tools/check-script.py` を通す。
2. **第 2 層（例外・D-08）**：第 1 層で実装できない機能に限り、索引（`data/api-index/`）収録済みの `documented` API を、`docs/08-documented-api-usage.md` の条件（未検証一覧と理由の明示、ヘッダ明記、`typeof` ガード、結果の還元）を満たして利用できる。
3. **禁止**：索引に無い API（例：v25.4 原典で不在と確定した `core.getTextureManager`、`core.setFov`）は使用禁止。

> **目視確認なし方針**：SSKB の実機検証は 2026-12-09 以降、実行完了・エラーなし・状態差分・プロパティ取得・スクリーンショット画像差分による自動判定を方針としており、目視確認は行わない（`sskb-ref/README.md`）。また macOS 実機での SSKB 自動検証は未実施である。

### 5.2 各アプリ・成果物の検証状態（本ドキュメント作成時点）

| 対象 | 検証状態 | 詳細・根拠 |
| --- | --- | --- |
| **SSKB（Stellarium 25.4）** | 一部実機検証済み（Windows） | 1,724 スロット中 `runtime-verified` 79 件 / `documented` 1,645 件（2026-12-09）。macOS 実機は未検証（`sskb-ref/README.md`、`docs__coverage.md`） |
| **Tcl/Tk 版（ISC 1.4g）** | 現行運用版（Mac 起動確認済み） | Windows で現行運用中、macOS 実機で起動確認済み（出典：ルート `README.md`〔`docs-push/README.md`〕）。Stellarium 24.4 / 25.4 対応記載だが、個別 API の 25.4 実機検証証明とは区別する（`sskb-ref/docs__06-field-reference-interstellar-console.md`） |
| **Mac ネイティブ版（`../mac-native/`）** | コンパイル・実機通信とも**未検証** | Linux 環境で作成・静的レビュー済み。macOS 上の `swift build` / `swift run` / DMG 生成 / Stellarium 通信は未実施（`mac-native-ref/README.md`） |
| **Qt 版（`../native-qt/`）** | Linux ビルド・単体テスト合格（Win/Mac 未検証） | Linux でビルド・Qt Test 4 スイート（URL 生成・フォームエンコード・JSON パース・サーバ・UI スモーク）合格（出典：ルート `README.md`〔`docs-push/README.md`〕）。Windows / macOS 実機ビルド、インストーラー（NSIS / MSIX / DMG）、GitHub Actions、実機 Stellarium 通信は未検証（`native-qt/README.md`） |
| **モバイル版構想** | 検討メモのみ | 未着手（`memo-push/docs/mobile-remote-memo.md`） |

---

## 参照元

- `reference/exec_isc.tcl`、`reference/iscserv.tcl`、`reference/isc-scheduler.tcl`
- `sskb-ref/README.md`、`sskb-ref/docs__00-mental-model.md`、`sskb-ref/docs__06-field-reference-interstellar-console.md`、`sskb-ref/docs__09-remote-control-api.md`、`sskb-ref/docs__coverage.md`、`sskb-ref/llms.txt`
- `INVENTORY.md`、`SPEC.md`、`mac-native-ref/README.md`、`mac-native-ref/SPEC.md`
- `native-qt/README.md`、`native-qt/SPEC.md`、`native-qt/INVENTORY.md`
- `memo-push/docs/mobile-remote-memo.md`
