# 02. Mac ネイティブ版 ― ビルドと実行

対象フォルダ：`mac-native/`（Swift + SwiftUI、macOS 14 以降、Apple Silicon）

## 必要なもの

- Mac（Apple Silicon、macOS 14 Sonoma 以降）
- Xcode、または Xcode Command Line Tools（コンパイラと SDK が入る）
- Stellarium 25.4（操作対象。後で起動する）
- このリポジトリのコピー（`git clone` 済み、または zip 展開済み）

Xcode が入っているかどうかは、ターミナルで次を実行すれば分かる。

```bash
swift --version
```

バージョンが表示されれば準備完了である。「command not found」や
インストールを促すダイアログが出た場合は、次を実行して指示に従う（数分かかる）。

```bash
xcode-select --install
```

## ビルドする

ターミナルでリポジトリのフォルダへ移動し、`mac-native` の中でビルドする。

```bash
cd mac-native
swift build
```

- 初回は数分かかることがある。2回目以降は速い
- 成功すると最後に `Build complete!` と表示される
- 警告（warning）がたくさん出ても、エラー（error）でなければ成功である。
  現時点では非推奨 API の警告が出る見込みだが、無視してよい

Web で言えば `npm install` と `npm run build` を合わせたようなものである。
外部ライブラリのダウンロードは無い（Apple 標準の部品だけで作られている）。

## 実行する

まず Stellarium を起動し、星空が表示されるまで待つ。その後で次を実行する。

```bash
swift run InterstellarConsole
```

ウィンドウが開けば成功である。起動モードを指定することもできる。

```bash
swift run InterstellarConsole --mode navi    # ナビゲーション（通常）
swift run InterstellarConsole --mode dome    # ドーム投影
swift run InterstellarConsole --mode gui     # GUI（レスキュー）
swift run InterstellarConsole --mode remote  # リモート操作
```

終了はウィンドウを閉じるか、ターミナルで `Ctrl + C` である。

## 前提条件の確認

- **Stellarium 側の受け口（ポート 8090）**：Tcl 版のセットアップ
  （`macos/setup_mac.command`）を実行済みであれば、Stellarium の設定ファイルに
  Remote Control の自動起動が書かれている。未実行の場合は、先に Tcl 版の
  セットアップを済ませること。スクリプト類（`.ssc`）の配置もそこで行われる
- **Tcl 版 ISC と同時起動しない**：両方がポート 8091 を取り合い、
  リモート ID の割当も壊れる。試すときはどちらか一方だけを起動する
- **ファイアウォール許可**：初回起動時に「ネットワーク接続を許可しますか」と
  聞かれたら許可する。8091 番ポートで待ち受けるためである

## よくあるつまずき

| 症状 | 原因と対処 |
|---|---|
| `swift: command not found` | Xcode Command Line Tools が無い。`xcode-select --install` を実行する |
| ビルドエラーが大量に出る | エラー全文をコピーして報告してほしい。CI（macOS ランナー）ではビルド成功を確認済みのため、環境差（Xcode の版など）を疑う |
| ウィンドウは開くが接続できない表示 | Stellarium が起動していない、または 8090 が開いていない。Stellarium を先に起動し直す |
| 「開発元を検証できないため開けません」 | 自分でビルドしたものでは通常出ない。出た場合は右クリック→「開く」を選ぶ |
| 日時シート／メディアシートが開かない | 修正済み（commit `b2732c1`）のはずの項目。開かない場合はその旨を報告してほしい |

## 次に読むもの

動いたら [04-試してほしいこと.md](04-試してほしいこと.md) のチェックリストへ進む。
他の人に渡せる形にしたい場合は [05-配布とデプロイ.md](05-配布とデプロイ.md) へ。
