# Interstellar Console (ISC)

Stellarium をプラネタリウム上映用に操作するためのソフトウェア「Interstellar Console (ISC)」の開発リポジトリである。
みさと天文台で開発・運用しており、ドーム投影と平面スクリーンの両方に対応する。

Stellarium 本体とは HTTP で連携する。ISC 側の GUI アプリが Stellarium の Remote Control API（8090）へスクリプト実行を送り、Stellarium 内で動く `.ssc` / `.inc` スクリプト群が表示を制御する。結果の受け渡しとリモート操作のために、ISC 側は互換サーバ（8091）も持つ。

## アプリ構成

| アプリ | フォルダ | 技術 | 対応 OS | 状態 |
| --- | --- | --- | --- | --- |
| Tcl/Tk 版（現行運用版） | `interstellar-console-windows/`、`macos/` | Tcl/Tk 8.6+ | Windows / macOS | 運用中。Mac 実機で起動確認済み |
| Mac ネイティブ版（Interstellar Console Native） | `mac-native/` | Swift / SwiftUI（外部依存なし） | macOS 14+ | フェーズ1（骨格・8090 クライアント・8091 互換サーバ、一部ボタン実結線）。CI でビルド・DMG 生成確認済み。実機での起動・Stellarium 接続は未検証 |
| Qt 版（Interstellar Console Qt） | `native-qt/` | Qt 6 Widgets / C++17 / CMake | Windows / macOS | フェーズ1（8タブ UI・8090 クライアント・8091 互換サーバ・主要ボタン実結線）。CI で Windows / macOS ビルド・テスト・インストーラー生成確認済み。実機での起動・Stellarium 接続は未検証 |

ネイティブ版2種は、既存の Interstellar Console（Tcl/Tk 版）環境へインストールしても上書きしないよう、アプリ名・実行ファイル名・Bundle Identifier・インストール先・ショートカット名をすべて別名にしてある（Mac ネイティブ版は「Interstellar Console Native」、Qt 版は「Interstellar Console Qt」）。ただし `.ssc` / `.inc` スクリプトと 8090 / 8091 ポートは共有仕様のため、同時起動はできない。

起動モードは各版共通で4種ある。Navigator（平面スクリーン）、Dome（ドーム投影）、GUI (Rescue)（既存 Stellarium へ接続する救済起動）、Remote（LAN 内の別端末からの遠隔操作）である。

Android / iOS 版は Remote 専用クライアントとして将来フェーズ候補であり、検討メモは [docs/mobile-remote-memo.md](docs/mobile-remote-memo.md) にある。手元の端末から操作する既存手段として Kindle ISC Remote（別リポジトリ `ehjivh/Kindle-ISC-Remote`）がある。

## ドキュメント

横断仕様とビルド・デプロイ方法は `docs/` にまとめてある。

- [docs/README.md](docs/README.md)：ドキュメント索引と読み順
- [docs/01-overview-and-architecture.md](docs/01-overview-and-architecture.md)：全体像とアーキテクチャ（本家・SSKB・各アプリの関係、8090 / 8091 の通信経路）
- [docs/02-stellarium-upstream.md](docs/02-stellarium-upstream.md)：Stellarium 本家の仕様（SSKB 準拠。スクリプティング、Remote Control API、設定、起動、データ配置、プラグイン・投影）
- [docs/03-apps-specification.md](docs/03-apps-specification.md)：各アプリの仕様（構成、フェーズ、共通プロトコル、UI 共通仕様、既知の制限）
- [docs/04-build-and-deploy.md](docs/04-build-and-deploy.md)：各アプリのビルド・デプロイ方法（インストーラー生成、署名、GitHub Actions、リリース手順、検証チェックリスト）
- [docs/mobile-remote-memo.md](docs/mobile-remote-memo.md)：Android / iOS 版の検討メモ

アプリ固有の詳細は各フォルダの README / SPEC / INVENTORY を正本とする。Stellarium のスクリプト API については、Stellarium Scripting Knowledge Base（SSKB、リポジトリ `ehjivh/-Stellarium-Scripting-Knowledge-Base`、Stellarium 25.4 基準）を正本とし、実在しない API を使わない。

その他の既存文書：[仕様書案.md](仕様書案.md)、[Mac対応の要点とWindowsとの差分.md](Mac対応の要点とWindowsとの差分.md)、[Mac版パス修正と診断ログ手順書.md](Mac版パス修正と診断ログ手順書.md)。

## 動作環境（共通）

- Stellarium v25.4 または v24.4（Remote Control プラグインを有効化すること）
- Tcl/Tk 版：Tcl/Tk 8.6 以上（macOS 標準の 8.5 系は不可。`brew install tcl-tk`）
- Mac ネイティブ版：macOS 14（Sonoma）以降、Apple Silicon
- Qt 版：Qt 6.4 以上、CMake 3.21 以上、C++17 コンパイラ（ビルド時）

## ビルドとデプロイ（概要）

詳細は [docs/04-build-and-deploy.md](docs/04-build-and-deploy.md) を参照すること。要点のみ示す。

### Tcl/Tk 版

- Windows：公開リポジトリ `ehjivh/interstellar-console` の `setup-25.4.exe`（または `setup-24.4.exe`）でインストールする
- macOS：パッケージのルートで次を実行する

  ```sh
  chmod +x macos/setup_mac.command macos/make_launchers.sh
  ./macos/setup_mac.command          # 言語を指定する場合: ./macos/setup_mac.command ja
  ```

  Stellarium / Tcl の確認、スクリプト・星座絵・風景データの配置（`~/Library/Application Support/Stellarium/` 配下）、デスクトップへのランチャー作成（ISC Navigator / ISC Dome / ISC GUI (Rescue) / ISC Remote）を行う。`.app` 内へ書き込むため、権限エラーになる場合は `sudo` で実行する。
- パッケージ作成：

  ```sh
  cd interstellar-console-windows
  ./interstellar-console/src/mk_pkg.sh <ソースディレクトリ名> <バージョン>
  ```

  Windows 用 ZIP と `interstellar-console_macos_<バージョン>.zip` が作成される。

### Mac ネイティブ版

```sh
cd mac-native
swift build
swift run InterstellarConsole
./packaging/build-dmg.sh          # 配布用 DMG を生成（--universal で arm64 + x86_64）
```

署名は ad-hoc が既定であり、Developer ID 署名と公証は資格情報を設定した場合のみ有効化する。

### Qt 版

```sh
cd native-qt
cmake --preset linux              # windows-msvc / windows-mingw / macos / linux
cmake --build --preset linux
ctest --preset linux
```

配布物は Windows が NSIS インストーラー（`.exe`）と MSIX、macOS が DMG である。生成スクリプトは `native-qt/packaging/` 配下にある（`windows/build-installer.ps1`、`windows/build-msix.ps1`、`macos/build-dmg.sh`）。MSIX は署名必須であり、当面は自己署名証明書での配布を前提とする。

GitHub Actions による自動ビルド・インストーラー生成のワークフローは `.github/workflows/` へ配置済みであり、Mac ネイティブ版 DMG、Qt 版 Windows NSIS・macOS DMG・MSIX の全経路が CI で成功している。`main` への push（対象フォルダ変更時）と Pull Request で自動実行され、タグ `v*` で Release へ添付される。手動実行（`workflow_dispatch`）では `publish_release` をオンにすると Release の作成・添付まで行い、`release_version`（`v` 付き・なし両対応）と `prerelease` で版と公開形態を指定できる。案ファイルの正本は各アプリの `packaging/github-actions-build.yml` であり、修正時は配置済みワークフローと両方へ同じ変更を入れる。MSIX は署名証明書未設定のため未署名であり、このままではインストールできない。

## 注意事項

- Tcl 版とネイティブ版（Mac ネイティブ版・Qt 版）は同時起動しないこと。8091 が競合し、リモート ID の割当も掃除されてしまう。実機確認時は Stellarium を先に起動してから ISC を起動する。
- macOS の Tcl 版では、Stellarium ウィンドウの最小化・前面化・最大化を AppleScript（System Events）で行うため、**システム設定 > プライバシーとセキュリティ > アクセシビリティ** で許可が必要である。
- 未署名・未公証の配布物では SmartScreen（Windows）や Gatekeeper（macOS）の警告が出る。開き方は各アプリの README に記載してある。
- ネイティブ版のビルドとインストーラー生成は GitHub Actions の Windows / macOS ランナーで確認済みであり、リリース v0.1.0（pre-release）が公開されている。実機での起動・ウィンドウ表示、実機 Stellarium との接続、署名・公証は未検証・未実施である。検証済み範囲は各アプリの README と [docs/03-apps-specification.md](docs/03-apps-specification.md) に明記してある。

## ライセンス

GPLv3。詳細は [LICENSE](LICENSE) を参照すること。星座絵（art）のライセンスは本家リポジトリ `ehjivh/interstellar-console` の `LICENCE.art.txt` を参照すること。Qt 版が同梱する Qt 本体は LGPL v3 であり、動的リンクを維持する（案内は `native-qt/packaging/LICENSE.Qt.txt`）。
