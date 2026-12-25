# 04. 各アプリのビルド・デプロイ方法

本書は、Interstellar Console（ISC）の各アプリ（Tcl/Tk 版、Mac ネイティブ版、Qt 版）について、前提環境、ビルド・パッケージング手順、GitHub Actions、標準リリース手順、トラブルシューティングを横断的にまとめる。

> **検証状態の注意**：2026-12-25、GitHub Actions の Windows / macOS ランナーで、Mac ネイティブ版 DMG と Qt 版インストーラー（NSIS / MSIX / DMG）の生成成功を確認した。実機での起動と Stellarium 接続、タグでの Release 生成、署名・公証は**未検証**である。MSIX は署名証明書未設定のため未署名であり、このままではインストールできない。コマンド・設定は各アプリのソースおよび `packaging/` 配下に基づく。

---

## 1. 前提環境の一覧

| アプリ | OS | 必須ツール・バージョン | パッケージング・任意ツール |
| --- | --- | --- | --- |
| **Tcl/Tk 版** | Windows 10/11（64-bit） | Stellarium 24.4 / 25.4、Tcl/Tk 8.6+（`wish` / `tclsh`）、`curl`、PowerShell | `setup-25.4.exe` / `setup-24.4.exe`（出典：ルート `README.md`） |
| **Tcl/Tk 版** | macOS | Stellarium 24.4 / 25.4（`/Applications/Stellarium.app`）、Tcl/Tk 8.6+（標準 8.5 系は不可、`brew install tcl-tk`）、`curl`、`osascript`（アクセシビリティ権限） | `macos/setup_mac.command`、`macos/make_launchers.sh`（出典：ルート `README.md`） |
| **Mac ネイティブ版** | macOS 14（Sonoma）+ | Swift 5.9+（SwiftPM、Apple Silicon 既定、外部依存なし） | DMG 作成に macOS 標準ツール（`codesign` 等）、公証に `Developer ID Application` 証明書・`notarytool`（任意） |
| **Qt 版** | Windows（MSVC） | Qt 6.4+（`Widgets`/`Network`/`Test`、`windeployqt.exe`）、CMake 3.21+、Visual Studio 2022（C++17） | NSIS 3.03+（`makensis.exe`）、MSIX に Windows 10/11 SDK（`makeappx.exe` / `signtool.exe`）（アイコンは配置済み） |
| **Qt 版** | Windows（MinGW） | Qt 6.4+（`mingw_64`、`windeployqt.exe`）、CMake 3.21+、MinGW-w64 GCC | 同上（NSIS / MSIX） |
| **Qt 版** | macOS 12+ | Qt 6.4+（`macdeployqt`）、CMake 3.21+、Xcode Command Line Tools（Apple Clang / `hdiutil`） | 配布署名・公証に `Developer ID Application` 証明書・`notarytool` / `stapler`（任意） |
| **Qt 版** | Linux（検証用） | Qt 6.4+、CMake 3.21+、C++17 対応 GCC 等 | 配布対象外（`cpack -G TGZ` で構成確認） |

---

## 2. Tcl/Tk 版のセットアップとデプロイ

### 2.1 配置先とランチャー

| 項目 | Windows | macOS |
| --- | --- | --- |
| Stellarium 実行ファイル | `C:/Program Files/Stellarium/stellarium.exe` | `/Applications/Stellarium.app/Contents/MacOS/stellarium` |
| スクリプト配置先（`.ssc` / `.inc`） | `%PROGRAMFILES%/Stellarium/scripts/interstellar-console`（`exec_isc.tcl` ブロック図記載） | `~/Library/Application Support/Stellarium/scripts/`（SSKB `docs/10` 記載） |
| Stellarium IO ディレクトリ | `%APPDATA%\Stellarium`（`%HOMEDRIVE%%HOMEPATH%/AppData/Roaming/Stellarium`） | `~/Library/Application Support/Stellarium` |

- **Windows（`setup-25.4.exe` / `setup-24.4.exe`）**：公開リポジトリ `ehjivh/interstellar-console` の `setup-25.4.exe`（または `setup-24.4.exe`）でインストールする（出典：ルート `README.md`〔`docs-push/README.md`〕）。インストーラー内部の詳細オプションは参照コピーに未同梱のため**未確認**。
- **macOS（`setup_mac.command`・ランチャー生成）**：パッケージのルートで以下を実行する（出典：ルート `README.md`〔`docs-push/README.md`〕）。

  ```sh
  chmod +x macos/setup_mac.command macos/make_launchers.sh
  ./macos/setup_mac.command          # 言語を指定する場合: ./macos/setup_mac.command ja
  ```

  - Stellarium / Tcl の確認、スクリプト・星座絵・風景データの配置（`~/Library/Application Support/Stellarium/` 配下）、およびデスクトップへの 4 ランチャー生成（`ISC Navigator` / `ISC Dome` / `ISC GUI (Rescue)` / `ISC Remote`）を行う。
  - `.app` 内への書き込みで権限エラーになる場合は `sudo` で実行する。
  - `control_stellarium_window`（`osascript` / System Events）を使う場合は、**システム設定 → プライバシーとセキュリティ → アクセシビリティ** でターミナル / `wish` に許可を与える（`reference/system-proc.tcl`）。
  - スクリプト本体の詳細な内部仕様は作業コピー未同梱のため**未確認**。
- **パッケージ作成（配布 ZIP）**（出典：ルート `README.md`〔`docs-push/README.md`〕）：

  ```sh
  cd interstellar-console-windows
  ./interstellar-console/src/mk_pkg.sh <ソースディレクトリ名> <バージョン>
  ```

  Windows 用 ZIP と `interstellar-console_macos_<バージョン>.zip` が生成される。

### 2.2 Stellarium 側の Remote Control 有効化

手動で設定する場合、ユーザーディレクトリ直下の `config.ini` に以下を設定して Stellarium を再起動する（[02-stellarium-upstream.md](02-stellarium-upstream.md) 第3.1節）。

```ini
[plugins_load_at_startup]
RemoteControl = true

[RemoteControl]
autostart = true
port = 8090
```

Tcl/Tk 版の `exec_isc.tcl` から起動する場合は、`isc-prepare.tcl` が `config.ini` に上記設定（`enable_cors = true`、`[localization]` の `sky_culture`・`app_locale`・`sky_locale`、v25 未満は `[color]` 軌道色）を確認・追記し、`stellarium_version.isc.txt` を書き出す（`reference/isc-prepare.tcl`）。

> **セキュリティ注意**：`enable_cors = true` や認証無効（既定 `use_password = false`）の状態で運用するため、外部ネットワークから到達できない `localhost` または閉じた LAN に限定する。

---

## 3. Mac ネイティブ版（`../mac-native/`）

Xcode プロジェクトは使わず、Swift Package Manager（`Package.swift`）でビルドする（`mac-native-ref/README.md`）。

### 3.1 ビルド・実行

```bash
cd mac-native
swift build
swift run InterstellarConsole

# 起動モード指定（--mode=dome 形式も可）
swift run InterstellarConsole --mode navi
swift run InterstellarConsole --mode dome
swift run InterstellarConsole --mode gui
swift run InterstellarConsole --mode remote
```

### 3.2 DMG 生成（`packaging/build-dmg.sh`）

SwiftPM のリリース実行ファイルから `InterstellarConsole.app` と `/Applications` シンボリックリンクを組み立て、`mac-native/dist/InterstellarConsole-<version>-macos.dmg`（既定バージョン `0.1.0`）を生成する。

```bash
cd mac-native
./packaging/build-dmg.sh

# バージョン・Universal（arm64 + x86_64）・出力先を指定する例
./packaging/build-dmg.sh --version 0.2.0 --universal --output-dir /path/to/out
```

- 既定の `CFBundleIdentifier` は `jp.misato.interstellar-console`（`--bundle-id` または環境変数 `BUNDLE_IDENTIFIER` で上書き可）。
- アプリアイコンは `mac-native/packaging/AppIcon.icns`（本家 Navigator アイコン由来）を配置済みで自動組み込みされる。`APP_ICON_PATH` で差し替えも可能。

### 3.3 署名・公証（Developer ID 配布）

既定は ad-hoc 署名（`codesign --force --deep --sign -`）・未公証である。警告を出さずに一般配布するには、Apple Developer Program、`Developer ID Application` 証明書、`notarytool` 用アプリ専用パスワードが必要。

```bash
# 初回のみキーチェーンプロファイルを登録
xcrun notarytool store-credentials "<プロファイル名>" \
  --apple-id "<Apple ID>" \
  --team-id "<Team ID>" \
  --password "<App 用パスワード>"

# 署名・公証・ステープルを一括実行
CODESIGN_IDENTITY="Developer ID Application: <組織名> (<Team ID>)" \
NOTARY_PROFILE="<プロファイル名>" \
./packaging/build-dmg.sh --version 0.2.0
```

`NOTARY_PROFILE` 未指定時は公証工程をスキップする。

### 3.4 インストールと Gatekeeper

1. DMG をマウントし、`InterstellarConsole.app` を `Applications` へドラッグ＆ドロップする。
2. 未署名・未公証ビルドで Gatekeeper にブロックされた場合（配布元を信頼できる場合のみ）：
   - Finder で `.app` を右クリック（Control＋クリック）→「開く」→確認ダイアログで「開く」、または
   - 「システム設定」→「プライバシーとセキュリティ」下部の「このまま開く」をクリックする。

> **参照元**：`mac-native-ref/README.md`、`mac-native-ref/SPEC.md` 第8節。

---

## 4. Qt 版（`../native-qt/`）

### 4.1 CMake プリセット 4 種でのビルドと `ctest`

`native-qt/` で実行する。`CMakePresets.json` の `CMAKE_PREFIX_PATH` は例示プレースホルダ（Windows は `6.8.0` 記載）のため、実環境に合わせて上書きする。

| プリセット名 | ジェネレータ | 出力先 | ビルド・テスト例 |
| --- | --- | --- | --- |
| `windows-msvc` | `Visual Studio 17 2022`（x64 / Release） | `build/windows-msvc` | `cmake --preset windows-msvc -DCMAKE_PREFIX_PATH="C:/Qt/<version>/msvc2022_64"` |
| `windows-mingw` | `MinGW Makefiles`（Release） | `build/windows-mingw` | `cmake --preset windows-mingw -DCMAKE_PREFIX_PATH="C:/Qt/<version>/mingw_64"` |
| `macos` | `Unix Makefiles`（Release） | `build/macos` | `cmake --preset macos -DCMAKE_PREFIX_PATH="/opt/homebrew/opt/qt"` |
| `linux` | `Unix Makefiles`（Release） | `build/linux` | `cmake --preset linux`（システム Qt 6 自動検出） |

各プリセット共通のビルド・テスト手順：

```bash
cmake --build --preset <preset-name>
ctest --preset <preset-name>
```

直接指定する場合（Linux 等）：

```bash
cd native-qt
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

`ctest` で実行されるテストは 4 スイート：`test_stellarium_client`、`test_isc_info_server`、`test_launch_mode`、`test_mainwindow_smoke`（`QT_QPA_PLATFORM=offscreen` 設定済み）。

> **重要**：**CPack 単体では Qt 本体の DLL / framework / プラグインは同梱されない**。Windows では `windeployqt`、macOS では `macdeployqt` を先に実行してから `cpack` を呼ぶ。`packaging/` 配下のスクリプトがこの順序を自動実行する。

### 4.2 Windows：NSIS インストーラー（`.exe`）

`native-qt/` の PowerShell で実行する（`makensis.exe` 未導入時でも CMake configure は通り、既定ジェネレータが `ZIP` へ切り替わる）。

```powershell
# MSVC 2022（既定）
powershell -ExecutionPolicy Bypass -File .\packaging\windows\build-installer.ps1 -QtDir "C:\Qt\<version>\msvc2022_64"

# MinGW
powershell -ExecutionPolicy Bypass -File .\packaging\windows\build-installer.ps1 -QtDir "C:\Qt\<version>\mingw_64" -Preset windows-mingw
```

- 出力：`build\<preset>\InterstellarConsole-<version>-windows-<arch>.exe`（規定インストール先 `C:\Program Files\InterstellarConsole\bin\interstellar-console.exe`）。
- 機能：スタートメニュー、任意のデスクトップショートカット、アンインストーラー、日英自動切替（CPack 既定テンプレートは ANSI のため文字化け回避としてライセンスページを省略し、`LICENSE.Qt.txt` を同梱＋スタートメニューから参照する）。
- SmartScreen：未署名のため「Windows によって PC が保護されました」と表示される場合がある。一般配布で警告を抑止するには EV / OV 証明書による `signtool` 署名が必要。

### 4.3 Windows：MSIX パッケージ（`.msix`）

既存 Win32 アプリを UWP 化せず **Desktop Bridge（`runFullTrust`）** で包む。インストール先は読み取り専用のため、設定は `QSettings`、IO ディレクトリ既定値は `QStandardPaths::AppDataLocation/isc_io` を使う（`native-qt/SPEC.md` 第10節）。

| 観点 | NSIS（`.exe`） | MSIX（`.msix`） |
| --- | --- | --- |
| 配布経路 | Web ダウンロード・共有フォルダ・USB | 自己署名サイドローディング、自己ホスト `.appinstaller`、将来 Store |
| 更新 | 手動上書き実行 | `.appinstaller` または Store による差分・自動更新 |
| アンインストール時のデータ | `QSettings` と AppData の `isc_io/` は残存 | MSIX 仮想化領域・パッケージデータは削除（外部指定 `isc_io/` は残存） |
| コード署名 | 未署名でも実行可（SmartScreen 警告あり） | **署名必須**（未署名はインストール不可） |

**アイコン**：本家ISCのモード別アイコン（Navigator=青／Dome=金／GUI=銀／Remote=桃）から生成し、`native-qt/packaging/windows/msix/Assets/`（モード別サブフォルダ＋scale-200）と `native-qt/packaging/icons/` へ配置済み。NSIS版はデスクトップとスタートメニューへ4モードのショートカット（`--mode`引数＋モード別アイコン）を作成し、Windows 10未満では中止、Stellarium不在時は警告する。MSIX版は4モードを別アプリ（ISC Navigator等）として登録する。

- `StoreLogo.png`（50×50、必須）
- `Square44x44Logo.png`（44×44、必須）
- `Square150x150Logo.png`（150×150、必須）
- `Wide310x150Logo.png`（310×150、任意）、`*.scale-200.png`（高 DPI、任意）

マスター画像（例：`icon-1024.png`、透過推奨）からの生成例（`native-qt/README.md`）：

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

**事前準備 2：自己署名証明書**（`.pfx` / `.cer` とパスワードは**絶対にリポジトリへコミットしない**）。`Subject` は `AppxManifest.xml` の `Publisher`（既定 `CN=Misato Observatory`）と完全一致させる。

```powershell
$cert = New-SelfSignedCertificate -Type Custom -Subject "CN=Misato Observatory" `
  -KeyUsage DigitalSignature -FriendlyName "Interstellar Console MSIX Dev Cert" `
  -CertStoreLocation "Cert:\CurrentUser\My" `
  -TextExtension @("2.5.29.37={text}1.3.6.1.5.5.7.3.3", "2.5.29.19={text}") `
  -NotAfter (Get-Date).AddYears(2)
$password = Read-Host -Prompt "PFX のパスワードを入力" -AsSecureString
Export-PfxCertificate -Cert $cert -FilePath "C:\path\to\outside-repo\isc-msix.pfx" -Password $password
Export-Certificate -Cert $cert -FilePath "C:\path\to\outside-repo\isc-msix.cer"
```

**生成**（パスワードは環境変数 `MSIX_CERT_PASSWORD` のみで渡す）：

```powershell
$env:QT_DIR = "C:\Qt\<version>\msvc2022_64"
$env:MSIX_CERT_PATH = "C:\path\to\outside-repo\isc-msix.pfx"
$env:MSIX_CERT_PASSWORD = "<PFX パスワード>"
powershell -ExecutionPolicy Bypass -File .\packaging\windows\build-msix.ps1
```

スクリプトは MSIX 内で実行できない `vc_redist` を混ぜないよう `windeployqt --no-compiler-runtime` を付与する。VC++ ランタイム不足時は再頒布可能パッケージ（x64）を導入するか、Store 提出時に `Microsoft.VCLibs` 依存を追加する。

`build-msix.ps1` の主な環境変数・引数（`native-qt/packaging/windows/build-msix.ps1`）：

| 環境変数 | 対応引数 | 必須 / 任意 | 説明・既定値 |
| --- | --- | --- | --- |
| `QT_DIR` | `-QtDir` | 必須 | Qt インストール先（`bin\windeployqt.exe` を含む） |
| `VERSION` | `-Version` | 任意 | 省略時は `CMakeLists.txt` から取得し 4 桁（`.0` 付加）へ整形 |
| `MSIX_CERT_PATH` | `-CertPath` | 任意 | 署名用 `.pfx` パス（未指定時は未署名生成＋警告） |
| `MSIX_CERT_PASSWORD` | （引数なし） | 任意 | `.pfx` パスワード（履歴残存防止のため環境変数のみ） |
| `MSIX_PUBLISHER` | `-Publisher` | 任意 | 証明書の `Subject` と完全一致必須（既定 `CN=Misato Observatory`） |
| `MSIX_IDENTITY_NAME` | `-IdentityName` | 任意 | 既定 `MisatoObservatory.InterstellarConsole` |
| `MSIX_TIMESTAMP_URL` | `-TimestampUrl` | 任意 | `signtool` タイムスタンプサーバ URL |
| `WINDOWS_SDK_BIN_DIR` | `-WindowsSdkBinDir` | 任意 | `makeappx.exe` / `signtool.exe` の配置先（省略時は自動探索） |

**利用者側の信頼登録とインストール**（公開証明書 `.cer` のみ配布。`.pfx` は配布禁止）：

```powershell
# 管理者権限 PowerShell（影響範囲の狭い TrustedPeople を優先）
Import-Certificate -FilePath ".\isc-msix.cer" -CertStoreLocation "Cert:\LocalMachine\TrustedPeople"
Add-AppxPackage -Path ".\InterstellarConsole-<version>-windows-x64.msix"
```

- **Microsoft Store 配布の前提**：Partner Center 登録とアプリ名予約、`AppxManifest.xml` の `Identity`（`Name` / `Publisher`）・`PublisherDisplayName` 差し替え、Store 側署名への移行、`runFullTrust` 理由説明と追加審査、`Microsoft.VCLibs.140.00.UWPDesktop` 依存明示。
- **`.appinstaller` 自己ホスト自動更新**：HTTPS サーバ上に XML（`Uri`・`MainPackage`・`UpdateSettings`）と信頼済み証明書署名済み `.msix` を配置する。MIME タイプ（`.msix` → `application/msix`、`.appinstaller` → `application/appinstaller`）と `Accept-Ranges: bytes` が必要。

### 4.4 macOS：DMG ディスクイメージ

```bash
cd native-qt
./packaging/macos/build-dmg.sh /opt/homebrew/opt/qt
# または QT_DIR="$HOME/Qt/<version>/macos" ./packaging/macos/build-dmg.sh
```

DMG の二重生成を避け、`/Applications` リンク・`README.md`・`LICENSE.Qt.txt` をまとめて配置するため、`macdeployqt` は **`-dmg` なし** で `.app` 展開のみに使用し、DMG 化は `cpack -G DragNDrop` で行う。最小 macOS バージョンは既定 `12.0`、Bundle ID は `jp.misato.interstellar-console`。

現在は未署名・未公証のため Gatekeeper 警告が出る。一般配布時は `.app` を `codesign --deep --force --options runtime --timestamp` → DMG 生成・署名 → `xcrun notarytool submit <dmg> --wait` → `xcrun stapler staple <dmg>` の順に行う。

### 4.5 Linux（検証用 TGZ）

```bash
cmake --preset linux && cmake --build --preset linux && ctest --preset linux
(cd build/linux && cpack -G TGZ)
```

### 4.6 Qt LGPL v3 の同梱注意

- 本アプリは Qt 6（`Widgets` / `Network` 等）を**動的リンク**（Windows: DLL、macOS: framework）で利用し、利用者が互換ライブラリへ差し替え可能な状態を維持する。
- 各パッケージには `README.md` と [`packaging/LICENSE.Qt.txt`](../native-qt/packaging/LICENSE.Qt.txt)（LGPL v3 本文・Qt ソース入手先の案内。ライセンス全文は複製していない）を同梱する。一般配布時は Qt インストール先の `Licenses/` も確認して必要文書を同梱する。
- 静的リンクで配布する場合は、Qt 商用ライセンスまたは LGPL v3 再リンク義務への対応が必要。

> **参照元**：`native-qt/README.md`、`native-qt/SPEC.md`、`native-qt/CMakeLists.txt`、`native-qt/CMakePresets.json`、`native-qt/packaging/` 一式。

---

## 5. GitHub Actions（2 件、配置済み）

> **配置状況**：両ワークフローとも `.github/workflows/` へ配置済みであり（2026-12-25）、`main` への push（対象フォルダ変更時）と Pull Request で自動実行され、タグ `v*` で Release 添付まで進み、手動実行（`workflow_dispatch`）もできる。案ファイルの正本は各アプリの `packaging/github-actions-build.yml` であり、修正時は packaging 側と配置済みワークフロー側の両方へ同じ変更を入れる。

### 5.1 Qt 版（`native-qt`）

- **配置先**：`.github/workflows/build-native-qt.yml`（表示名「Build Native Qt Installers」）。案ファイルの正本は `../native-qt/packaging/github-actions-build.yml`
- **トリガー**：`main` への push / PR、タグ `v*` push、`workflow_dispatch`
- **ジョブ構成**：
  1. `build`（`windows-2022` / `macos-15`、Qt `6.8.1` 固定）：configure / build / `ctest`、`windeployqt`・NSIS（`installer-windows`）、`macdeployqt`・`cpack -G DragNDrop`（`installer-macos`）。Secrets 設定時のみ署名（＋macOS 公証）。Windows ランナーは Visual Studio 2022 搭載の `windows-2022`、macOS ランナーは AGL フレームワーク削除の影響を避けるため `macos-15` に固定している。
  2. `build-msix`（`windows-2022`、Qt `6.8.1`）：`build-msix.ps1` で MSIX 生成（`installer-windows-msix`）。**`native-qt/packaging/windows/msix/Assets/` のモード別サブフォルダ（navigator / dome / gui / remote）の PNG が前提**（配置済み）。
  3. `release`（`ubuntu-latest`、タグ `v*` のみ、`permissions: contents: write`）：全 Artifact 取得、`SHA256SUMS.txt` 生成、GitHub Release へ添付。
- **必要な GitHub Actions Secrets 名**（未設定時は未署名で生成）：
  - Windows NSIS：`WINDOWS_CODESIGN_PFX_BASE64`、`WINDOWS_CODESIGN_PASSWORD`、`WINDOWS_CODESIGN_TIMESTAMP_URL`（任意）
  - Windows MSIX：`WINDOWS_MSIX_CERT_PFX_BASE64`、`WINDOWS_MSIX_CERT_PASSWORD`、`WINDOWS_MSIX_PUBLISHER`（任意）、`WINDOWS_MSIX_TIMESTAMP_URL`（任意）
  - macOS：`APPLE_CERTIFICATE_P12_BASE64`、`APPLE_CERTIFICATE_PASSWORD`、`APPLE_SIGNING_IDENTITY`、`APPLE_ID`、`APPLE_TEAM_ID`、`APPLE_APP_SPECIFIC_PASSWORD`

### 5.2 Mac ネイティブ版（`mac-native`）

- **配置先**：`.github/workflows/mac-native-build.yml`（表示名「Build Mac Native DMG」）。案ファイルの正本は `../mac-native/packaging/github-actions-build.yml`
- **ジョブ構成**：`macos-15` ランナーで `swift build`（`Tests/` があれば `swift test`）と `bash mac-native/packaging/build-dmg.sh` を実行し、DMG を Artifact（`InterstellarConsole-macos-dmg`）としてアップロード。タグ `v*` push 時は Release へ添付する。
- **必要な GitHub Actions Secrets 名**（未設定時は ad-hoc 署名 DMG を生成）：
  - `APPLE_DEVELOPER_CERTIFICATE_P12_BASE64`、`APPLE_DEVELOPER_CERTIFICATE_PASSWORD`、`CODESIGN_IDENTITY`、`APPLE_ID`、`APPLE_APP_SPECIFIC_PASSWORD`、`APPLE_TEAM_ID`

> **注意**：Mac ネイティブ版と Qt 版で macOS 署名用の Secret 名が一部異なる（例：`CODESIGN_IDENTITY` と `APPLE_SIGNING_IDENTITY`）。両方を有効化する際はリポジトリ設定で混同しないこと。

---

## 6. リリース手順の標準形

### 6.1 バージョン付け・タグ・成果物命名規則

- **バージョン**：セマンティックバージョニング（`Major.Minor.Patch`、現行ネイティブ版はいずれも `0.1.0`）。Qt 版は `native-qt/CMakeLists.txt` の `project(... VERSION ...)` が正本（MSIX は自動で 4 桁 `Major.Minor.Build.0` へ変換）。
- **タグ**：`v<Major>.<Minor>.<Patch>`（例：`v0.1.0`）。Mac ネイティブ版 `build-dmg.sh` は先頭の `v` を自動除去する。

| 成果物 | 命名規則 |
| --- | --- |
| Mac ネイティブ版 DMG | `InterstellarConsole-<version>-macos.dmg`（`mac-native/dist/`） |
| Qt 版 Windows NSIS | `InterstellarConsole-<version>-windows-<arch>.exe`（`x64` / `x86` / `arm64`） |
| Qt 版 Windows MSIX | `InterstellarConsole-<version>-windows-x64.msix` |
| Qt 版 macOS DMG | `InterstellarConsole-<version>-macos.dmg` |
| Qt 版 Linux（検証用） | `InterstellarConsole-<version>-linux-<arch>.tar.gz` |
| チェックサム（CI Release） | `SHA256SUMS.txt`（Qt 版ワークフロー案） |

### 6.2 リリース前検証チェックリスト

- [ ] **ビルド**：対象 OS・プリセットで警告・エラーなくビルド完了（Qt 版は `windows-msvc` / `macos`、Mac 版は `swift build`）。
- [ ] **自動テスト**：Qt 版は `ctest` 全 4 スイート合格、Mac 版は `Tests/` 導入後に `swift test` 合格。
- [ ] **実機 Stellarium 接続**：
  - `GET /api/main/status` で日時・場所・`selectioninfo` が表示されること（`Reload` ボタン）。
  - 下部 `EXEC` で `.ssc`（`scripts/run`）と 1 行コード（`scripts/direct`）が動作すること。
  - `curl -i http://localhost:8091/`（`ok`）と `curl -i http://localhost:8091/new_remote_id`（`1`〜`9`）が応答すること。
  - 設定変更後の再起動で永続化値が復元されること。
- [ ] **インストーラー生成・インストール確認**：
  - NSIS `.exe`：クリーンまたは別端末でインストール・起動・アンインストールを確認。
  - MSIX `.msix`：`.cer` 登録後の `Add-AppxPackage`、起動、`AppDataLocation/isc_io` への書き込み、削除を確認。
  - DMG：マウント、`Applications` への配置、起動、Qt ランタイム（Qt 版）の同梱を確認。
  - LGPL v3 案内（`LICENSE.Qt.txt`）と `README.md` の同梱を確認。

---

## 7. トラブルシューティング

| 症状 | 主な原因 | 対処 |
| --- | --- | --- |
| **8090 に接続できない** | Stellarium 未起動、RemoteControl 無効／`autostart = false`、ポート相違 | `config.ini` の `[plugins_load_at_startup] RemoteControl = true`・`[RemoteControl] autostart = true`・`port = 8090` を確認して Stellarium を再起動。直後の `log.txt` も確認する |
| **8091 が起動できない／競合警告** | 別アプリ（`iscserv.tcl` や別 ISC）が 8091 を使用中 | **Tcl 版とネイティブ版の Host 同時起動は禁止**。不要な `tclsh` / `wish` / 他 ISC を停止するか、Remote クライアント側を `--mode remote` で起動する |
| **LAN の Remote 端末から繋がらない** | OS ファイアウォールによる 8090 / 8091 遮断、または認証設定 | **閉じた LAN 内でのみ** 8090 / 8091 を許可する（インターネット側へ絶対に公開しない）。`use_password=true` の場合は認証情報一致を確認 |
| **Stellarium が突然落ちる／無応答** | `scripts/direct` への複数行・制御構文送信、または大型スクリーンショット撮影中のメインスレッド占有 | 制御構文・複数行は `.ssc` 側へ移す。無応答時は即座に終了扱いにせず上限まで待機する（`sskb-ref/docs__09-remote-control-api.md`） |
| **Windows SmartScreen 警告** | 未署名 NSIS `.exe` | 信頼できる配布元のみ「詳細情報」→「実行」。一般配布時は EV / OV 証明書で `signtool` 署名する |
| **macOS Gatekeeper 警告** | ad-hoc 署名・未署名／未公証 `.app`・`.dmg` | 右クリック→「開く」または「プライバシーとセキュリティ」→「このまま開く」。一般配布時は Developer ID 署名＋公証＋ステープルを行う |
| **MSIX がインストールできない** | 未署名、`.cer` 未登録、`Publisher` と証明書 `Subject` の不一致 | `build-msix.ps1` で署名済みか、`Publisher` 一致、`Cert:\LocalMachine\TrustedPeople` への `.cer` 登録を確認する |
| **PowerShell で `.ps1` が拒否される** | 実行ポリシー制限 | `-ExecutionPolicy Bypass` 付きで実行するか、`Set-ExecutionPolicy -Scope CurrentUser RemoteSigned` を設定する |
| **MSIX / 配布版で設定・IO が保存されない** | 読み取り専用領域の指定 | IO ディレクトリは既定の `QStandardPaths::AppDataLocation/isc_io` など書き込み可能な場所を使う |
| **Tcl 版 macOS でウィンドウ制御が効かない** | `osascript` のアクセシビリティ権限不足 | システム設定→プライバシーとセキュリティ→アクセシビリティでターミナル / `wish` を許可する |
| **原因不明の Stellarium 異常** | 起動時エラー・プラグイン未読込 | ユーザーディレクトリ直下の `log.txt` は**起動ごとに上書き**されるため、再現直後に確保して確認する |
