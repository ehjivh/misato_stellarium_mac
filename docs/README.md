# Interstellar Console（ISC）ドキュメント索引

本ディレクトリ（`docs/`）は、Interstellar Console（ISC）の横断ドキュメント群である。Stellarium 本家（上流）の仕様要約、ISC 各アプリに共通するアーキテクチャとプロトコル、ビルド・デプロイ・リリースの標準手順をまとめる。

資料に無い事項は推測で補わず、「未確認」または「未検証」と明記している。

## 読み順

想定読者は、ISC の運用担当者、アプリ開発者（Mac ネイティブ版・Qt 版・将来のモバイル版）、およびドキュメント／スクリプト整備を担当するエンジニアである。

1. [01-overview-and-architecture.md](01-overview-and-architecture.md) — 全体像、通信経路、起動モード4種、検証状態の考え方
2. [02-stellarium-upstream.md](02-stellarium-upstream.md) — Stellarium 25.4 本家の仕様要約（SSKB 準拠）
3. [03-apps-specification.md](03-apps-specification.md) — Tcl/Tk 版・Mac ネイティブ版・Qt 版の仕様と共通プロトコル／UI
4. [04-build-and-deploy.md](04-build-and-deploy.md) — 前提環境、ビルド、パッケージング、GitHub Actions、リリース手順、トラブルシューティング
5. [mobile-remote-memo.md](mobile-remote-memo.md) — 将来のモバイル版（Android / iOS）検討メモ
6. [beginner/README.md](beginner/README.md) — ネイティブアプリ開発が初めての人向けの入門ガイド

## ファイル一覧

| ファイル | 内容 |
| --- | --- |
| [README.md](README.md) | 本ファイル。ドキュメント索引と読み順 |
| [01-overview-and-architecture.md](01-overview-and-architecture.md) | Stellarium・SSKB・ISC 各アプリ・Kindle ISC Remote・将来モバイル版の関係、8090 / 8091 / `.ssc` / 結果ファイルの通信経路、起動モード4種、検証状態 |
| [02-stellarium-upstream.md](02-stellarium-upstream.md) | Stellarium 25.4 基準の SSKB 要約（スクリプト実行モデル、Remote Control API、設定とユーザーディレクトリ、CLI、データ形式、プラグイン・投影・ショートカット、ライセンス） |
| [03-apps-specification.md](03-apps-specification.md) | アプリ一覧、Tcl/Tk 版・Mac ネイティブ版・Qt 版の仕様とフェーズ範囲、共通プロトコル（8090 / 8091 / リモート ID 1〜9）、UI 共通仕様、モバイル版構想要約、既知の制限 |
| [04-build-and-deploy.md](04-build-and-deploy.md) | アプリ別前提環境、Tcl/Tk 版配置、Mac ネイティブ版（SwiftPM / DMG）、Qt 版（CMake プリセット・NSIS・MSIX・DMG・LGPL v3）、GitHub Actions 2件、リリース手順、トラブルシューティング |
| [mobile-remote-memo.md](mobile-remote-memo.md) | Android / iOS 版を Remote 専用クライアントとして進める場合の技術見通し・制約・候補 |
| [beginner/](beginner/README.md) | 初心者向けガイド（全体像、Mac ネイティブ版・Qt 版のビルドと実行、試してほしいこと、配布とデプロイ） |

## 役割分担

重複や記述の乖離を防ぐため、情報の正本を次のように分担する。

| 層 | 配置場所 | 担当する情報 |
| --- | --- | --- |
| 横断仕様・運用索引 | 本ディレクトリ（`docs/`） | システム全体像、共通プロトコル（8090 / 8091）、UI 共通仕様、Stellarium 上流仕様の要約、アプリ横断のビルド・デプロイ・リリース手順、トラブルシューティング |
| アプリ固有の詳細 | 各アプリフォルダ（`../mac-native/`、`../native-qt/`） | 構成、全画面要素の棚卸し（`INVENTORY.md`）、技術選定と実装仕様（`SPEC.md`）、個別手順・制限（`README.md`）、ビルド・パッケージ定義（`CMakeLists.txt`、`packaging/` 等） |
| Stellarium 上流の正本 | SSKB リポジトリ（`ehjivh/-Stellarium-Scripting-Knowledge-Base`） | Stellarium 25.4 のオブジェクト・スロット索引、`allowlist`、Remote Control 原典調査、設定・CLI・データ形式・プラグインの詳細 |

横断ルールや複数アプリにまたがる仕様を変更した場合は `docs/` を更新し、特定アプリの実装詳細や画面結線状況は各アプリフォルダ内の `INVENTORY.md` / `README.md` / `SPEC.md` を更新する。Stellarium 25.4 自体の挙動・API 検証状況は SSKB 側を正本とする。

## アプリ別の文書

| 対象 | README | 仕様書（SPEC） | 棚卸し表（INVENTORY） |
| --- | --- | --- | --- |
| Mac ネイティブ版（SwiftUI） | [../mac-native/README.md](../mac-native/README.md) | [../mac-native/SPEC.md](../mac-native/SPEC.md) | [../mac-native/INVENTORY.md](../mac-native/INVENTORY.md) |
| Qt 版（Qt 6 Widgets） | [../native-qt/README.md](../native-qt/README.md) | [../native-qt/SPEC.md](../native-qt/SPEC.md) | [../native-qt/INVENTORY.md](../native-qt/INVENTORY.md) |

## その他の文書

- [../README.md](../README.md) — リポジトリ全体の概要、アプリ構成、動作環境、ビルド・デプロイ要点
- [../仕様書案.md](../仕様書案.md) — 仕様書案
- [../Mac対応の要点とWindowsとの差分.md](../Mac対応の要点とWindowsとの差分.md) — Mac 対応の要点と Windows との差分
- [../Mac版パス修正と診断ログ手順書.md](../Mac版パス修正と診断ログ手順書.md) — Mac 版パス修正と診断ログ手順書

## 関連リポジトリ

| リポジトリ / プロジェクト | 役割 | ライセンス / 備考 |
| --- | --- | --- |
| `ehjivh/misato_stellarium_mac` | 本リポジトリ。ISC の macOS 対応版およびネイティブ再実装（Mac ネイティブ版・Qt 版）と本ドキュメント群 | GPLv3（[../LICENSE](../LICENSE)）。Qt 本体は LGPL v3 動的リンク。星座絵（art）は本家リポジトリの `LICENCE.art.txt` 参照 |
| `ehjivh/-Stellarium-Scripting-Knowledge-Base`（SSKB） | Stellarium 25.4 の API・スクリプト・Remote Control・運用知識をまとめた構造化ナレッジベースと自動検証ツール群 | `GPL-2.0-or-later` |
| `ehjivh/interstellar-console` | ISC の本家リポジトリ（Windows 10/11 64-bit・Stellarium 24.4 / 25.4 基準の Tcl/Tk GUI と `.ssc` / `.inc` スクリプト群） | 本体は GPLv3（`LICENCE.interstellar-console.txt`）、`art/` の星座絵は別ライセンス（`LICENCE.art.txt`）。上流バージョンは `1.4g` |
| Kindle ISC Remote | LAN 経由で Host に接続する既存リモートクライアント。一般／星座（春夏秋冬）／天体／設定の画面切り分け、8090 へ POST・8091 から GET、リモート ID 1〜9 を使用 | 別リポジトリ `ehjivh/Kindle-ISC-Remote`。ライセンス詳細は未確認 |
