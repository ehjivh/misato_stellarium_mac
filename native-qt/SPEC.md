# Interstellar Console Qt（クロスプラットフォーム・ネイティブ版、Qt 6）仕様書 v0.1

## 1. 目的

既存 Tcl/Tk 版 Interstellar Console（ISC）の GUI を、**Windows と macOS の両方で動く単一コードベースのネイティブアプリ**として再実装する。
既存の Tcl 版（`reference/`）および Stellarium 内で動く `.ssc` / `.inc` スクリプトは変更せず、そのまま共有利用する。
成果物はすべて `native-qt/` 配下に配置する。

## 2. 前提と規模

- 置き換え対象は Tcl 層（`misato-gui.tcl`、`date-gui.tcl`、`media-gui.tcl`、`iscserv.tcl` など計 18 ファイル）。
- Stellarium 側の `.ssc` / `.inc` スクリプト仕様の変更は前提にしない。
- 完全同等化はフェーズ 1〜4 に分けて段階的に進める。

## 3. 技術選定と理由

採用技術：**Qt 6 Widgets（C++17）+ CMake**（使用モジュール：`Widgets` / `Network` / `Test` のみ。QML・サードパーティ依存なし）。

### 選定理由

1. **Stellarium 本体との整合性**：Stellarium 自体が Qt（C++）製であり、ビルド環境・配布形態（`windeployqt` / `macdeployqt`）・保守スキルの整合が高い。
2. **Tcl/Tk 版レイアウトとの相性**：Tk の `labelframe`＋ボタン列タブ＋高密度フォームを、`QGroupBox` とレイアウトマネージャ、一括スタイルシート（QSS）で素直に再現できる。
3. **標準ライブラリだけで完結**：`QNetworkAccessManager`、`QTcpServer`、`QSettings`、`QtTest` が標準で揃い、サードパーティ依存ゼロを満たせる。
4. **単一コードベース**：Windows / macOS（＋ Linux 開発環境）を同じ C++17 ソースと CMake プロジェクトでビルド・テストできる。

### 他候補との比較（簡潔版）

| 技術候補 | 利点 | 本件での課題 | 判定 |
| --- | --- | --- | --- |
| **Qt 6 Widgets（C++17）** | 単一コードベース、Stellarium と同系統、Tk 風高密度 UI に強い、標準機能だけで完結 | LGPL v3 動的リンク配布の配慮が必要 | **採用** |
| **Tauri（Rust + WebView）** | 軽量でクロスプラットフォーム | Web フロントエンド＋Node/npm 依存が増え、デスクトップ固有の同期や高密度パネル設計が二重化する | 不採用 |
| **Avalonia（.NET / C#）** | 単一コードベースで XAML ベース | .NET ランタイム同梱・配布構成が増え、Stellarium の Qt/C++ 文化圏から離れる | 不採用 |
| **SwiftUI + WinUI 3** | 各 OS で最もネイティブな見た目 | コードベースが 2 つになり保守コストが倍増する（画面・通信・サーバを二重実装） | 不採用 |

## 4. アーキテクチャ（フェーズ4）

```
[ISC Qt 版 (native-qt)] --HTTP 8090--> [Stellarium RemoteControl]
   |                                        |
   |  GET  /api/main/status                 | .ssc / direct を実行
   |  POST /api/scripts/run                 v
   |  POST /api/scripts/direct       [scripts/interstellar-console/]
   |
   +-- ISC Info Server (HTTP 8091, QTcpServer)
       host モード（navi/dome/gui）で自動起動、remote モードでは起動しない
       GET /               -> "ok\r\n"
       GET /new_remote_id  -> isc_remote/1..9 の排他割当（IP 単位）
       GET /<path>         -> IO ディレクトリ内ファイル配信（.. 防御付き）
       非 GET              -> 501 Not Implemented
```

### レイヤー構成

- `src/core/`：起動モード引数解析（`LaunchMode`）、`QSettings` 永続化（`AppSettingsStore`）、コマンド生成・HTML 整形・`objects_*.txt` パース/探索・星ラベル CSV 処理（`StellariumCommands`）、日時調整・天文時刻 CSV/ユーザ時刻/Sky Image パース・フラグ判定・8091 URL 導出（`DateMediaCommands`）、フェーズ4純粋関数（`Phase4Commands`：`config.ini` 差分変換・スケジューラ判定・`black-mask` / `date-monitor_conf.txt` / `list_host.txt` / `/new_remote_id` パース・方角切替・時計モード・日英辞書・OS 別コマンド仕様）
- `src/network/`：`StellariumClient`（非同期 HTTP、5 秒タイムアウト、区切り文字のみのフォームエンコード、`.ssc` / `direct` 混在直列キュー、JSON 要約パーサ、周期ポーリング用サイレント取得、8091 GET ヘルパー）
- `src/server/`：`IscInfoServer`（`QTcpServer`、起動時 `isc_remote/1..9` 掃除、IPv4-mapped IPv6 正規化、パストラバーサル拒否）
- `src/ui/`：`Theme`（QSS ダークテーマ）、`MainWindow`、各パネル（`QGroupBox` ベース、全フェーズ結線済み）、`DatePanel`（日時 GUI 非モーダルダイアログ・グリッド更新 4 本結線）、`MediaPanel`（Media GUI 非モーダルダイアログ）、`Phase4Services`（`IscScheduler` / `StellariumPreparer` / `ProcessControl` / `BuiltinTextEditorDialog` / `EditorService` / `ClockOverlayWidget` / `ClockWindowController` / `BlackMaskWindow` / `RemoteHostDialog`）
- `tests/`：Qt Test 7 スイート（ネットワーク・サーバ・引数/設定・UI スモーク・フェーズ2コマンド/パース/HTML整形・フェーズ3日時/メディアコマンド・フェーズ4純粋関数/引数/設定）

## 5. UI 同等性（ダークテーマ配色）

Tcl 版実測値を QSS で一括適用する。

| 要素 | 色 |
| --- | --- |
| 背景 | `#000000` |
| 通常ボタン背景 / 文字 | `#383838` / `#ff6060` |
| 選択中タブ背景 / 文字 | `#d08000` / `#000000` |
| ラベル文字 | `#ff5050` |
| セクション見出し背景 / 文字 | `#501010` / `#ff7070` |
| 入力欄背景 / 文字 | `#303030` / `#ffe000` |
| 終了ボタン（`終`）背景 / 文字 | `#701010` / `#ff9090` |
| `Reload` ボタン背景 | `#203060` |

上部バー（`GUI` フレーム＋`Selection` 8 タブ）、中央パネル群（タブごとに `INVENTORY.md` の構成どおり切替）、下部バー（`Log / Send or Exec an SSC`＋`Options`）で構成する。

## 6. 設定の永続化

`QSettings("MisatoObservatory", "InterstellarConsoleQt")` を使い、以下を保存・復元する。

- Stellarium 接続先ホスト / ポート / スクリプトディレクトリ
- ISC Info Server ポート / IO ディレクトリ（既定 `<QStandardPaths::AppDataLocation>/isc_io`。`isc_remote/` もその配下へ作成。MSIX の読み取り専用インストール先への書き込みを避けつつ NSIS 版・ポータブル実行とも共通化し、設定タブで任意パスへ変更可能）
- 起動モード（`navi` / `dome` / `gui` / `remote`）
- Large GUI（フォント拡大）
- 外部 Editor フラグ、App Language（Stellarium 表示言語）
- ウィンドウサイズ
- フェーズ4設定（安全側既定値：`uiLanguage="ja"`、`schedulerEnabled=false`、`prepareOnStartup=false`、`manageStellariumProcess=false`、`stellariumExecutablePath=""`、`blackMaskSpec=""`）

## 7. 送信の安全性制約

- `POST /api/scripts/direct` および `run` は `application/x-www-form-urlencoded; charset=utf-8` で送信する。Stellarium の RemoteControl が解釈できるよう、スラッシュ・括弧・引用符等はエンコードせず区切り文字・空白・非ASCIIのみをパーセントエンコードする。
- `direct` に複数行（`\n` / `\r`）を送ると Stellarium がクラッシュする恐れがあるため、送信前に拒否してログへ理由を出す。
- 複数命令が必要なボタン（星座絵 `1`〜`5`、軌道一括、全初期化など）は `StellariumClient::sendCommands` / `sendDirectLines` の直列キュー経由で 1 件ずつ順序送信する。
- 下部バーで `http://` / `https://` URL が入力されている場合は送信せずログで案内する。

## 8. フェーズ計画

- **フェーズ1（完了）**：棚卸し対応付け、CMake プロジェクト、全パネル配置、ダークテーマ、`StellariumClient` 基盤、`ISC Info Server` 互換、設定永続化、単体テスト、ドキュメント
- **フェーズ2（完了）**：Selection 系全ボタンの `.ssc` / `direct` 結線、`objects_*.txt` / `list_fov-circular.txt` 読込、`selectioninfo` HTML 整形、混在直列コマンドキュー、単体テスト追加
- **フェーズ3（完了）**：`date-gui.tcl` / `media-gui.tcl` の同等実装（`DateMediaCommands`、`DatePanel`、`MediaPanel`、`StellariumClient` のサイレントポーリングおよび 8091 GET、`test_phase3_commands` 追加）
- **フェーズ4（完了）**：`Phase4Commands` / `Phase4Services` による `isc-scheduler`（既定 OFF・`settings.ioDirectory` 参照・開始時既存フラグ非削除）、`isc-prepare`（不足分のみ追記・冪等・初回バックアップ）、`date-monitor`（円弧文字描画・PC 時刻フォールバック・影省略・`source` 無視）、`black-mask`（5 秒監視・3 回連続失敗クローズ）、OS 別プロセス/ウィンドウ制御（既定 OFF）、内蔵/外部エディタ連携、グリッド更新 4 本結線、待機/非常用終了メニュー、Dome 方角切替、Remote 接続先選択・`/new_remote_id`・手動/接続時 `FlagDomeMode` 追従、日英 UI 切替、`test_phase4_commands` 追加。実機未検証項目（Qt6 ビルド/`ctest`・プロセス管理・macOS `osascript` 権限・時計円弧配置・黒マスク最前面・Remote 追従）は `README.md` に明記

## 9. 制約

- `reference/`、ルートの `INVENTORY.md`・`SPEC.md` は変更しない。
- 個人情報・認証情報・実ネットワークアドレスをコードやドキュメントに書かない。
- 既存 `.ssc` / `.inc` の仕様変更を前提にしない。

## 10. 配布方式の決定事項

- **パッケージ共通仕様**
  - CMake / `install()` / `CPack` でパッケージ設定を一元管理する。
  - パッケージ名は `InterstellarConsoleQt`、ベンダー名は `Misato Observatory`、バージョンは `project(... VERSION ...)` から取得する。
  - CPack 単体では Qt 本体の DLL / framework / プラグインは同梱されないため、`windeployqt` / `macdeployqt` を先に実行してから `cpack` を呼ぶ前提とする。
  - LGPL v3 対応として、Qt の動的リンクを維持し、ライセンス全文を複製しない案内ファイル（`packaging/LICENSE.Qt.txt`）と `README.md` を各パッケージに同梱する。
- **Windows：NSIS（`.exe`）＋ MSIX（`.msix`）の併用**
  - **NSIS（`.exe`）**：CPack `NSIS` ジェネレータ（`InterstellarConsole-<version>-windows-<arch>.exe`）。WiX 等と比べて導入・保守が軽く、GitHub Actions（`windows-latest`）で扱いやすい。スタートメニューショートカット、任意のデスクトップショートカット、アンインストーラー、Windows 表示言語に応じた日本語／英語対応を標準テンプレートだけで実現できる。`makensis` 未検出時は既定ジェネレータを `ZIP` へ切り替える。CPack 既定の NSIS テンプレートは ANSI モードのため、UTF-8 日本語ライセンス表示の文字化けを避ける目的でライセンスページ表示を省略し、`LICENSE.Qt.txt` の同梱とスタートメニューリンクで案内する。
  - **MSIX（`.msix`）**：Win32 アプリを UWP 化せずそのまま包む **Desktop Bridge（フルトラスト方式）** を採用する（`EntryPoint="Windows.FullTrustApplication"`、`desktop:Extension Category="windows.fullTrustProcess"`、`rescap:Capability Name="runFullTrust"`）。マニフェスト雛形は `packaging/windows/msix/AppxManifest.xml.in`（`Windows.Desktop` MinVersion `10.0.17763.0`＝Windows 10 1809 以降目安、`ja-JP` / `en-US`）、生成スクリプトは `packaging/windows/build-msix.ps1` とする。
  - **書き込み先**：MSIX のインストール先は読み取り専用のため、設定は `QSettings`（レジストリ／AppData）、IO ディレクトリ（`isc_io/` および `isc_remote/`）の既定値は `QStandardPaths::AppDataLocation` 配下に統一し、実行ファイル隣には書き込まない。
  - **アイコンアセット**：リポジトリにプレースホルダ画像を置かず、`packaging/windows/msix/Assets/` に実アセットを配置してパッケージを生成する。
  - **自動更新**：Store 非経由の自己ホスト型 `.appinstaller` ファイル配布を選択肢として位置づける。
- **macOS：DMG 方式**
  - 採用形式：カスタム `packaging/macos/Info.plist.in`（Bundle Identifier、表示名、最小 macOS バージョン `12.0` 等）＋ `macdeployqt`（`-dmg` なし）＋ CPack `DragNDrop`（`InterstellarConsole-<version>-macos.dmg`）。
  - 理由：`macdeployqt -dmg` と `CPack DragNDrop` を併用すると DMG が二重生成されるため、前者で `.app` への Qt 展開のみを行い、後者で `/Applications` リンク・`README.md`・`LICENSE.Qt.txt` をまとめて DMG 化する単一方式とした。これにより命名規則とボリューム名を CMake 側で一元管理でき、将来 `.app` への `codesign` を間に挟みやすい。
- **コード署名・公証の方針**
  - **NSIS（`.exe`）/ macOS（`.dmg`）**：当面は未署名・未公証とし、Windows SmartScreen / macOS Gatekeeper の警告が出る前提と回避方法を README に明記する。
  - **MSIX（`.msix`）**：署名が必須のため、**当面は自己署名証明書で配布**（利用者側で公開証明書 `.cer` の信頼登録を行う）し、**Microsoft Store 配布は将来候補**（Store 側が署名、`Identity` の割当値への変更・`runFullTrust` 審査が必要）とする。証明書・パスワードはリポジトリに含めず、環境変数／GitHub Actions Secrets 経由でのみ受け取る。
  - GitHub Actions ワークフロー案（`packaging/github-actions-build.yml`）に Secrets 設定時のみ署名・公証を実行する条件分岐をあらかじめ組み込む（MSIX は未設定時は未署名生成＋警告）。
- **Linux**
  - インストーラー配布対象外。CPack `TGZ`（`InterstellarConsole-<version>-linux-<arch>.tar.gz`）で `install()` / `CPack` 構成を検証する。
