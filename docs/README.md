# Interstellar Console（ISC）ドキュメント索引

本ディレクトリ（`docs/`）は、リポジトリ `ehjivh/misato_stellarium_mac` における Interstellar Console（ISC）プロジェクトの横断ドキュメント群である。Stellarium 本家（上流）の仕様要約、ISC 各アプリに共通するアーキテクチャとプロトコル、ビルド・デプロイ・リリースの標準手順をまとめる。

> **注記**：記述は参照資料（SSKB、Tcl/Tk 版ソース、`mac-native/`、`native-qt/`、`mobile-remote-memo.md`）に基づく。資料に無い事項は推測で補わず、「未確認」または「未検証」と明記している。

---

## 1. 想定読者と読み順

想定読者は、ISC の運用担当者、アプリ開発者（Mac ネイティブ版・Qt 版・将来のモバイル版）、およびドキュメント／スクリプト整備を担当するエンジニア・AI エージェントである。

推奨する読み順は次のとおり。

1. [01-overview-and-architecture.md](01-overview-and-architecture.md) — 全体像、通信経路、起動モード4種、検証状態の考え方
2. [02-stellarium-upstream.md](02-stellarium-upstream.md) — Stellarium 25.4 本家の仕様要約（SSKB 準拠）
3. [03-apps-specification.md](03-apps-specification.md) — Tcl/Tk 版・Mac ネイティブ版・Qt 版の仕様と共通プロトコル／UI
4. [04-build-and-deploy.md](04-build-and-deploy.md) — 前提環境、ビルド、パッケージング、CI 案、リリース手順、トラブルシューティング
5. [mobile-remote-memo.md](mobile-remote-memo.md) — 将来のモバイル版（Android / iOS）検討メモ（既存公開済み）

---

## 2. ファイル一覧と要約

| ファイル | 状態 | 内容の要約 |
| --- | --- | --- |
| [README.md](README.md) | 本ファイル | ドキュメント索引、読み順、役割分担、関連リポジトリ、既存文書への案内 |
| [01-overview-and-architecture.md](01-overview-and-architecture.md) | 新規 | Stellarium・SSKB・ISC 各アプリ・Kindle ISC Remote・将来モバイル版の関係図、8090 / 8091 / `.ssc` / 結果ファイルの通信経路、起動モード4種、検証状態の2層モデル |
| [02-stellarium-upstream.md](02-stellarium-upstream.md) | 新規 | Stellarium 25.4 基準の SSKB 要約（スクリプト実行モデル、Remote Control API、設定とユーザーディレクトリ、CLI、データ形式、プラグイン・投影・ショートカット、ライセンス） |
| [03-apps-specification.md](03-apps-specification.md) | 新規 | アプリ一覧表、Tcl/Tk 版・Mac ネイティブ版・Qt 版の仕様とフェーズ範囲、共通プロトコル（8090 / 8091 / リモート ID 1〜9）、UI 共通仕様、モバイル版構想要約、既知の制限 |
| [04-build-and-deploy.md](04-build-and-deploy.md) | 新規 | アプリ別前提環境、Tcl/Tk 版配置、Mac ネイティブ版（SwiftPM / DMG）、Qt 版（CMake プリセット・NSIS・MSIX・DMG・TGZ・LGPL v3）、GitHub Actions 2件（配置済み）、リリース手順、トラブルシューティング |
| [mobile-remote-memo.md](mobile-remote-memo.md) | 既存公開済み | Android / iOS 版を Remote 専用クライアントとして進める場合の技術見通し・制約・候補（記録日 2026-12-20） |

---

## 3. 本ドキュメント群と各アプリ文書の役割分担

重複や記述の乖離を防ぐため、情報の正本（Single Source of Truth）を次のように分担する。

| 層 | 配置場所 | 担当する情報 |
| --- | --- | --- |
| **横断仕様・運用索引** | 本ディレクトリ（`docs/`） | システム全体像、共通プロトコル（8090 / 8091）、UI 共通仕様、Stellarium 上流仕様の要約、アプリ横断のビルド・デプロイ・リリース手順、トラブルシューティング |
| **アプリ固有の詳細** | 各アプリフォルダ（`../mac-native/`、`../native-qt/` 等） | クラス／モジュール構成、全画面要素の棚卸し（`INVENTORY.md`）、技術選定と実装仕様（`SPEC.md`）、個別手順・制限（`README.md`）、ビルド・パッケージ定義（`CMakeLists.txt`、`packaging/` 等） |
| **Stellarium 上流の正本** | SSKB リポジトリ（`ehjivh/-Stellarium-Scripting-Knowledge-Base`） | Stellarium 25.4 の全36オブジェクト・1,724スロット索引、`allowlist`、`verification.json`、Remote Control 原典調査、設定・CLI・データ形式・プラグインの詳細 |

横断ルールや複数アプリにまたがる仕様を変更した場合は `docs/` を更新し、特定アプリの実装詳細や画面結線状況は各アプリフォルダ内の `INVENTORY.md` / `README.md` / `SPEC.md` を更新する。Stellarium 25.4 自体の挙動・API 検証状況は SSKB 側を正本とする。

---

## 4. 関連リポジトリと役割

| リポジトリ / プロジェクト | 役割 | ライセンス / 備考 |
| --- | --- | --- |
| `ehjivh/misato_stellarium_mac` | 本リポジトリ。ISC の macOS 対応版およびネイティブ再実装（Mac ネイティブ版・Qt 版）、本ドキュメント群を管理 | GPL（`LICENCE.interstellar-console.txt` / `LICENCE.art.txt`。Qt 本体は LGPL v3 動的リンク。出典：ルート `README.md`〔`docs-push/README.md`〕） |
| `ehjivh/-Stellarium-Scripting-Knowledge-Base`（SSKB） | Stellarium 25.4 の API・スクリプト・Remote Control・運用知識をまとめた構造化ナレッジベースと自動検証ツール群 | `GPL-2.0-or-later`（2026-12-09 確定、private で開始し公開予定。出典：`sskb-ref/README.md`） |
| `ehjivh/interstellar-console` | ISC の公開上流リポジトリ（Windows 10/11 64-bit・Stellarium 24.4 / 25.4 基準の Tcl/Tk GUI と `.ssc` / `.inc` スクリプト群） | 本体は GPL v3 以降（`LICENCE.interstellar-console.txt`）、`art/` の星座絵は ISC と組み合わせる場合に限る別ライセンス。SSKB 調査基準：commit `56183f3d0be48241ae11746f98dd9888bb87780d`（2026-11-14、`VERSION.txt` `1.4g`）。出典：`sskb-ref/docs__06-field-reference-interstellar-console.md` |
| Kindle ISC Remote | LAN 経由で Host に接続する既存リモートクライアント。一般／星座（春夏秋冬）／天体／設定の画面切り分け、8090 へ POST・8091 から GET、リモート ID 1〜9 を使用 | 別リポジトリ `ehjivh/Kindle-ISC-Remote`（出典：ルート `README.md`〔`docs-push/README.md`〕）。ライセンス詳細は未確認 |

---

## 5. 既存文書への案内

### 5.1 アプリ別の既存文書

| 対象 | README | 仕様書（SPEC） | 棚卸し表（INVENTORY） |
| --- | --- | --- | --- |
| Mac ネイティブ版（SwiftUI） | [../mac-native/README.md](../mac-native/README.md) | [../mac-native/SPEC.md](../mac-native/SPEC.md) | [../mac-native/INVENTORY.md](../mac-native/INVENTORY.md) |
| Qt 版（Qt 6 Widgets） | [../native-qt/README.md](../native-qt/README.md) | [../native-qt/SPEC.md](../native-qt/SPEC.md) | [../native-qt/INVENTORY.md](../native-qt/INVENTORY.md) |

> **配置パスの注記**：本リポジトリ内の既存文書へのリンクは `docs/` から見た相対パス（`../mac-native/...`、`../native-qt/...`）で統一している。作成時点の作業コピーでは Mac ネイティブ版文書が `mac-native-ref/` に置かれていたが、リポジトリ側の実配置フォルダ名 `mac-native/`（`mac-native-ref/SPEC.md`・`memo-push/docs/mobile-remote-memo.md` 記載）に合わせてリンクしている。

### 5.2 その他の既存文書

- **モバイル版検討メモ**：[mobile-remote-memo.md](mobile-remote-memo.md)（本リポジトリの `docs/mobile-remote-memo.md` として既に公開済み）
- **リポジトリ直下の文書**（リンク先はルート `README.md`〔`docs-push/README.md`〕の記載に基づく）：
  - [../README.md](../README.md) — リポジトリ全体の概要、アプリ構成、動作環境、ビルド・デプロイ要点
  - [../仕様書案.md](../仕様書案.md) — 仕様書案（作業コピー未同梱のため詳細内容は未確認）
  - [../Mac対応の要点とWindowsとの差分.md](../Mac対応の要点とWindowsとの差分.md) — Mac 対応の要点と Windows との差分（作業コピー未同梱のため詳細内容は未確認）
  - [../Mac版パス修正と診断ログ手順書.md](../Mac版パス修正と診断ログ手順書.md) — Mac 版パス修正と診断ログ手順書（作業コピー未同梱のため詳細内容は未確認）
- **既存 Tcl 版フォルダ（`interstellar-console-windows/`・`macos/`）配下の文書**：作業コピーに実物が含まれていないため、正確なファイル名・リンク先は**未確認**である。
  - なお、作成時の作業コピーのルートには `INVENTORY.md` と `SPEC.md`（Mac ネイティブ版フェーズ1の棚卸し表と仕様書）が存在したが、`mac-native-ref/INVENTORY.md` と同一内容であり、`SPEC.md` は `mac-native-ref/SPEC.md` の第8節「配布方式」追加前の版であった。

---

## 6. 本ドキュメント作成時の主な参照資料

| 区分 | 参照した資料 |
| --- | --- |
| SSKB 参照コピー | `sskb-ref/`（`README.md`、`docs__00-mental-model.md`、`docs__06-field-reference-interstellar-console.md`、`docs__09-remote-control-api.md`、`docs__10-config-and-user-directory.md`、`docs__11-startup-and-cli.md`、`docs__12-data-formats-and-placement.md`、`docs__13-plugins-projection-shortcuts.md`、`docs__coverage.md`、`llms.txt`） |
| Tcl/Tk 版ソース | `reference/`（18ファイル：`misato-gui.tcl`、`date-gui.tcl`、`media-gui.tcl`、`iscserv.tcl`、`exec_iscserv.tcl`、`exec_isc.tcl`、`isc-prepare.tcl`、`isc-scheduler.tcl`、`system-proc.tcl`、`base-proc.tcl`、`local-config.tcl`、`isc-proc.tcl`、`date-monitor.tcl`、`black-mask.tcl`、`splash.tcl`、`create_star-labels_csv.tcl`、`transl.ja.tcl`、`transl.en.tcl`） |
| Mac ネイティブ版文書 | ルートの `INVENTORY.md` / `SPEC.md`、`mac-native-ref/`（`README.md` / `SPEC.md` / `INVENTORY.md`） |
| Qt 版文書・ビルド定義 | `native-qt/`（`README.md` / `SPEC.md` / `INVENTORY.md` / `CMakeLists.txt` / `CMakePresets.json` / `packaging/` 一式 / `src/` 一部） |
| モバイル検討メモ | `memo-push/docs/mobile-remote-memo.md` |
| リポジトリルート README 案 | `docs-push/README.md`（外部配置・読み取り専用として参照） |
