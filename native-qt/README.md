# Interstellar Console（Qt 6 Widgets 版）

みさと天文台のプラネタリウム制御ソフト「Interstellar Console（ISC）」の、Windows / macOS 両対応を目指したクロスプラットフォーム・ネイティブ版です。
既存の Tcl/Tk 版 GUI を Qt 6 Widgets（C++17 + CMake）で置き換え、Stellarium 内で動く `.ssc` / `.inc` スクリプトはそのまま共有利用します。

本リポジトリにはフェーズ1（プロジェクト骨格・UI 全パネル配置・Stellarium 通信基盤・ISC Info Server 互換・設定永続化・単体テスト）が含まれます。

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

Homebrew 以外の Qt（Qt Online Installer 等）を使う場合は `~/Qt/<version>/macos` のように指定します。ビルドすると `build/macos/interstellar-console.app` が生成されます。

#### Linux

```bash
cmake --preset linux
cmake --build --preset linux
ctest --preset linux
```

別ディレクトリに導入した Qt を使う場合は `-DCMAKE_PREFIX_PATH=/path/to/qt` を追加してください。

## 起動方法とモード

```bash
./build/interstellar-console --mode gui
```

| オプション | 内容 |
| --- | --- |
| `--mode navi` | Navigator モード（Host 扱い、Info Server 自動起動） |
| `--mode dome` | Dome モード（Host 扱い、General に「方角切替」を表示、Info Server 自動起動） |
| `--mode gui` | GUI (Rescue) モード（既定値、Host 扱い、Info Server 自動起動） |
| `--mode remote` | Remote モード（`終` ボタン非表示、Info Server は起動しない） |
| `-h`, `--help` | 使い方を表示して終了 |

設定タブ（Configuration パネル）で変更した接続先（既定 `http://localhost:8090`）、スクリプトディレクトリ（既定 `interstellar-console`）、Info Server ポート（既定 `8091`）、IO ディレクトリ（既定 `<実行ファイル配置先>/isc_io`）、起動モード、Large GUI（フォント拡大）、ウィンドウサイズは `QSettings`（組織名 `MisatoObservatory` / アプリ名 `InterstellarConsole`）へ保存されます。

## フェーズ1で動作する主な機能

- ダークテーマ（Tcl 版の配色に準拠）と全 8 タブ（一般／星座 春／星座 夏／星座 秋／星座 冬／天体／情報／設定）および全パネルのボタン配置
- `StellariumClient`（HTTP 8090）：
  - `Reload` ボタン：`GET /api/main/status` を実行し、日時・選択天体名を `Object Info` とステータスバーに表示
  - 実結線済みボタン：星座名称 `ON`/`Off`、星座線 `ON`/`Off`、星座絵 `Off`/`1`〜`5`、方角 `ON`/`Off`、座標線 表示 `ON`/`Off`、`クリップボードへコピー`
  - その他のボタンは押下時にログへ「未結線（フェーズ2）: ...」と表示します
- 下部 `Log / Send or Exec an SSC` 欄：
  - `.ssc` で終わる入力 → `POST /api/scripts/run`（`id=<scriptDir>/<file>.ssc`）
  - それ以外 → `POST /api/scripts/direct`（`code=<1行>`）
  - 複数行入力は Stellarium クラッシュ防止のため送信を拒否し、ログに理由を出します
- `ISC Info Server`（HTTP 8091 互換）：
  - `GET /` → `ok\r\n`
  - `GET /new_remote_id` → `isc_remote/1`〜`9` の排他割当（IP 単位、起動時に既存割当を掃除）
  - `GET /<path>` → IO ディレクトリ内のファイル配信（`..` 等のトラバーサルは `404` で拒否）
  - 非 `GET` → `501 Not Implemented`
  - ポート競合などで起動できない場合はログに警告を出し、アプリ本体はそのまま継続します

## 配布手順と Qt ライセンス（LGPL v3）

### Windows

```powershell
C:\Qt\<version>\msvc2022_64\bin\windeployqt.exe --release build\windows-msvc\Release\interstellar-console.exe
```

MinGW 版を使う場合は対応する `mingw_64\bin\windeployqt.exe` を実行してください。

### macOS

```bash
/opt/homebrew/opt/qt/bin/macdeployqt build/macos/interstellar-console.app
```

配布前にコード署名と公証（notarization）を行う場合は、環境に合わせた証明書で実施してください。

### Qt LGPL v3 に関する前提

- 本アプリは **Qt 6 を動的リンク** して配布する前提です（`windeployqt` / `macdeployqt` は DLL / framework を同梱する形式）。
- 配布物には LGPL v3 のライセンス文・Qt 使用表記を含め、利用者が Qt ライブラリを差し替えられる状態（動的リンク維持）を保ってください。
- 静的リンクで配布する場合は、Qt 商用ライセンスまたは GPL/LGPL の再リンク義務への対応が必要になります。

## 既知の制限（フェーズ1時点）

- Windows / macOS 実機でのビルド、`windeployqt` / `macdeployqt` によるパッケージ化は本環境（Linux）では未検証です。
- 起動中の実機 Stellarium との HTTP 通信は未検証です（URL 生成・フォームエンコード・JSON パースを単体テストで検証済み）。
- `General` / `Constellation`（上記結線済みを除く）/ 季節別 4 種 / `Solar System` / `Objects` / `Grid Lines` / `Configuration` の大半のボタンは骨格配置のみで未結線です。
- `日時` GUI、`Media` GUI、`isc-scheduler`、`date-monitor`、`black-mask`、`isc-prepare`、Remote モードの自動追従、Stellarium の起動・終了制御は未実装です。
- `ISC Info Server` のポート番号や IO ディレクトリを設定画面で変更した場合は、アプリを再起動すると新しい値で待ち受けます。

## フェーズ計画

- **フェーズ1（今回）**：棚卸し対応付け、CMake + Qt 6 Widgets 骨格、ダークテーマと全 8 タブ・全パネル配置、`StellariumClient` 基盤と一部ボタン結線、`ISC Info Server` 互換、`QSettings` 永続化、単体テスト、ドキュメント
- **フェーズ2**：Selection 系コントロールの `.ssc` / `direct` 全面結線、`objects_*.txt` 読込、`selectioninfo` の HTML 整形強化
- **フェーズ3**：`date-gui.tcl`（日時変更・惑星出入時刻・PC 時刻・ユーザ時刻リスト）、`media-gui.tcl`（Sky Image 一覧・表示/Solo・編集）の同等実装
- **フェーズ4**：`isc-scheduler` 相当、`isc-prepare` 相当、Remote モード詳細（`list_host.txt`・ID 取得・追従）、Dome モード固有処理（`date-monitor`・`black-mask`・フルスクリーン）、Stellarium 起動/終了管理、日英切替、仕上げ
