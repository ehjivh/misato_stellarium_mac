# Interstellar Console Mac ネイティブ版（フェーズ1）

Windows / Tcl/Tk 版 Interstellar Console（ISC）の GUI 層を、Swift / SwiftUI で macOS ネイティブアプリとして再実装したプロジェクトです。  
既存の `.ssc` / `.inc` スクリプト仕様を変更せずにそのまま利用する前提で、まずは **フェーズ1（棚卸しと骨格）** を実装しています。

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

## アーキテクチャ概要

- **Stellarium クライアント（ポート 8090）**: `Services/StellariumClient.swift`
  - `POST /api/scripts/run`（`id=<scriptDir>/<file>.ssc`）
  - `POST /api/scripts/direct`（`code=<1行スクリプト>`、複数行はクラッシュ防止のため送信拒否）
  - `GET /api/main/status`（JSON オブジェクト検証＋バージョン差異に強い Optional デコード）
- **ISC Info Server 互換サーバ（ポート 8091）**: `Services/ISCInfoServer.swift`
  - `GET /` → `ok\r\n`（疎通確認）
  - `GET /new_remote_id` → `isc_remote/1..9` による IP 単位の排他割当（IPv4-mapped IPv6 を IPv4 正規化）
  - `GET /<path>` → 設定ルートディレクトリ配下の結果ファイル等をバイナリ透過＋CRLF→LF 正規化で配信（パストラバーサル拒否、`Content-Length` 付与）
  - 非 `GET` メソッド → `501 Not Implemented Error`
- **設定の永続化**: `Services/SettingsStore.swift`
  - 保存先: `~/Library/Application Support/Stellarium/isc-mac-native/settings.json`
  - 既存の `config.ini` や `initialSettings.isc.txt` とは衝突しません。

---

## フェーズ1の到達範囲と Mac 実機での確認手順

### 実装済み（フェーズ1）
- Tcl 版全18ファイル・全タブ・全パネル・`date-gui` / `media-gui`・起動モード4種の棚卸し正本（[INVENTORY.md](INVENTORY.md)）
- ダークテーマ（通常ボタン背景 `#383838`・文字 `#ff6060`、選択中タブ `#d08000`・黒文字、`labelframe` 風グループ枠）
- 上部バー（`GUI` / `Selection` 8タブ）、中央マルチカラムパネル骨格、下部バー（`Log / Send or Exec an SSC` / `Options`）
- `StellariumClient`（8090）による `main/status` 取得、`.ssc` 実行、`direct` 1行送信
- `ISCInfoServer`（8091）の内蔵起動・停止・再起動と `iscserv.tcl` 互換エンドポイント
- `Configuration` タブでの接続設定・モード既定値・Large GUI 設定と JSON 永続化
- `Object Info` タブでの `main/status` 要約・`selectioninfo` 生文字列・生 JSON・動作ログ表示とクリップボードコピー
- `date-gui` / `media-gui` のスタブシート表示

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

- **コンパイル未検証**: 本コードは Linux 環境で作成・静的レビューしたため、macOS 実機での `swift build` / `swift run` および Stellarium との実通信検証は**未実施**です。初回ビルド時に SwiftUI / AppKit / Network の細部で警告や修正が必要になる可能性があります。
- **フェーズ2未対応**: `General` / `Constellation` / 季節別星座4種 / `Solar System` / `Objects` / `Grid Lines` / `Configuration` の各ボタンは配置骨格のみで、対応する `.ssc` や `direct` 呼び出しへの結線は未実装です（押下時はログへ案内を表示します）。`selectioninfo` の HTML→プレーンテキスト整形もフェーズ2予定です。
- **フェーズ3未対応**: `date-gui.tcl`（日時操作・惑星出入時刻・ユーザ時刻）および `media-gui.tcl`（`list_sky-image.txt` 読込・Sky Image 表示制御）はスタブシートのみです。
- **フェーズ4未対応**: Stellarium 本体の起動・終了管理、`config.ini` 準備（`isc-prepare` 相当）、スケジューラ（`isc-scheduler` 相当）、時計オーバーレイ（`date-monitor`）、黒マスク（`black-mask`）、`終` ボタンの待機/終了メニュー、Remote 接続先選択ダイアログと ID 自動取得、日英多言語切替は未実装です。
- **URL 送信ガード**: 下部バーの `Doc` ボタンで表示された `http://` / `https://` URL は、誤送信防止のため **EXEC** 時に Stellarium へ送信せずログ案内のみ行います。
