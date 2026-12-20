# 02. Stellarium 本家の仕様（SSKB 準拠）

本書は、Stellarium Scripting Knowledge Base（SSKB、リポジトリ `ehjivh/-Stellarium-Scripting-Knowledge-Base`）に基づき、Interstellar Console（ISC）の設計・運用に関わる Stellarium 本家（上流）の仕様を要約したものである。

> **正本について**：本書は要点の要約であり、詳細・最新数値・個別メソッド表は **SSKB を正本** とする。SSKB に無い事項は推測で補わず、「未確認」と明記する。

---

## 1. 対象バージョンと SSKB の位置づけ

- **対象バージョン**：Stellarium **25.4**（公式ドキュメントは `https://stellarium.org/doc/25.0/` 配下。`doc/25.4/` ではない）。`doc/26.0/` は差分参照のみに留め、25.4 の根拠には使わない。
- **SSKB の目的**：実在しない API（捏造 API）を生成・使用せず、Stellarium 25.4 で動作するスクリプト（`.ssc` / `.inc`）と設定・運用連携を行うための構造化ナレッジベース。
- **捏造・不在 API の実例**：ISC 上流（`show_blackhole_image.ssc`）に残存する `core.getTextureManager` と `core.setFov` は、2026-12-05 に v25.4 原典（`StelMainScriptAPI.hpp` / `StelScriptMgr.cpp` / `StelTextureMgr.hpp`）で**利用不可と確定**している。代替は `core.loadSkyImage`（中心座標指定オーバーロード）と `StelMovementMgr.setFov`（または `zoomTo`）である。

### SSKB 収録・検証の現況（SSKB `README.md` / `docs/coverage.md` 引用）

| 指標 | 値 | 備考 |
| --- | --- | --- |
| 収録オブジェクト数 / 公式列挙数 | **36 / 36（100.0%）** | `core` 1件＋コア23件＋プラグイン12件 |
| 抽出 `public slots` 総件数 | **1,724 件** | `builtin` 1,143 件 / `plugin-bundled` 581 件 |
| `allowlist` 件数（生成時に使用可能） | **87 件** | 2026-12-05 に診断用 4 件追加で 83 → 87 件 |
| `runtime-verified` 件数 | **79 件** | Windows 実機基準（2026-12-09 自動検証プログラム初回実行時点） |
| `documented` 件数 | **1,645 件** | 出典確認済み・実機未検証 |
| 星座英語通称（`constellation-english-names.json`） | **88 件** | 実機出力と ISC 変換表 88 件が順序含め全一致（2026-12-05） |

- 検証環境の基準は **Windows** であり、macOS 実機での SSKB 自動検証は未実施。
- 2026-12-09 以降は目視確認を行わず、実行完了・状態差分・プロパティ取得・画像差分による自動判定を採用している。
- 参照手順の原則：まず `data/api-index/manifest.json` を読み、対象シャード `data/api-index/<オブジェクト名>.json` のみを読む。統合版 `data/api-index.json` は原則全文を読まない。

### 収録オブジェクト別サマリー（SSKB `docs/coverage.md` 抜粋）

| 区分 | オブジェクト（クラスが異なる場合のみ括弧記）・抽出スロット数 |
| --- | --- |
| **`builtin`（24 件 / 1,143 スロット）** | `GridLinesMgr`（243）、`SolarSystem`（143）、`core`（`StelMainScriptAPI`, 140）、`NebulaMgr`（118）、`LandscapeMgr`（112）、`StelMovementMgr`（71）、`ConstellationMgr`（70）、`StelSkyDrawer`（56）、`AsterismMgr`（31）、`SpecialMarkersMgr`（24）、`StelVideoMgr`（22）、`StarMgr`（19）、`ScreenImageMgr`（14）、`CustomObjectMgr`（13）、`LabelMgr`（13）、`HighlightMgr`（8）、`MilkyWay`（8）、`MarkerMgr`（7）、`SporadicMeteorMgr`（7）、`StelAudioMgr`（7）、`StelSkyLayerMgr`（7）、`ZodiacalLight`（6）、`HipsMgr`（3）、`StelActionMgr`（1） |
| **`plugin-bundled`（12 件 / 581 スロット）** | `ArchaeoLines`（131）、`Oculars`（112）、`Satellites`（104）、`Calendars`（81）、`Exoplanets`（27）、`NavStars`（27）、`MeteorShowers`（`MeteorShowersMgr`, 27）、`Pulsars`（19）、`TelescopeControl`（19）、`Quasars`（13）、`Observability`（13）、`EquationOfTime`（8） |

> 参照（詳細は SSKB を正本とする）：`README.md`、`docs/coverage.md`、`llms.txt`、`docs/06-field-reference-interstellar-console.md`（`sskb-ref/README.md`、`sskb-ref/docs__coverage.md`、`sskb-ref/llms.txt`、`sskb-ref/docs__06-field-reference-interstellar-console.md`）。

---

## 2. スクリプティング（`.ssc` / `.inc`）

### 2.1 実行モデルとオブジェクト名

- スクリプト言語は **ECMAScript** である。Stellarium 固有機能は C++ 側コンポーネントの `public slot` 経由で呼ぶ（一般の C++ メソッドは直接呼べない）。
- オブジェクト名の規則と例外：
  - `StelMainScriptAPI` は **`core`** として公開される。
  - その他の対象クラスは原則としてクラス名と同名（例：`ConstellationMgr`、`LabelMgr`、`StelMovementMgr`）。
  - 例外：**`MeteorShowersMgr` は `MeteorShowers`** として公開される。クラス名からオブジェクト名を推測してはならない。
  - `StelSkyDrawer` は `StelModule` ではない。
- `const` 宣言は当初保守的サブセットで禁止していたが、2026-12-06 の実機プローブで使用可能と確定し解禁された。

### 2.2 状態管理と時刻系・座標系

- スクリプトはステートフル（時刻・タイムレート・観測地・表示フラグ・ID 管理のラベル／マーカー／画像が終了後も残る）であるため、**初期化（退避・設定）→ 本文 → 後始末（削除・復元）** の 3 部構成を必須とする。
- `core.wait(t)`（秒）の待機中もシミュレーション時刻はタイムレートに従って進む（待機 ≠ 時刻停止）。
- 時刻表現の主な使い分け：
  - 日時文字列：`core.setDate(dateStr, [spec], [dateIsDT])` / `core.getDate([spec])`（`spec` に `"utc"` / `"local"` を明示する。ISC は運用操作が `"local"`、暦計算が `"utc"`）。
  - タイムレート：`core.setTimeRate(ts)` / `core.getTimeRate()` の単位は **実時間に対する倍率**（`1.0` = 実時間、`0` = 停止、負 = 逆行、`60` = 1分/秒、`3600` = 1時間/秒、`86400` = 1日/秒）。公式ヘッダ見出しに「JDay/sec」表記が残るが、引数説明と実運用は倍率である。一方、Remote Control の `time.timerate` は **JDay/sec**（実時間は約 `1.1574074074074073e-05`）である点に注意する。
  - 移動・ズームの `duration` は秒、ラベル・マーカーの `autoDeleteTimeoutMs` はミリ秒。
- 座標系・角度・引数順の注意点：
  - `core.moveToAltAzi(alt, azi, [duration])` は **高度 → 方位** だが、`LabelMgr.labelHorizon(text, az, alt, ...)` / `MarkerMgr.markerHorizon` は **方位 → 高度** で順序が逆。
  - 角度単位は度が主だが、`StelMovementMgr.panView(deltaAz, deltaAlt)` のように **ラジアン** の API もある。
  - `core.setObserverLocation(longitude, latitude, altitude, ...)` は **経度 → 緯度 → 標高（m）** の順。
  - 色指定は `new Color(r, g, b).toVec3f()` が ISC の定型（`Vec3f()` / `Vec3d()` 直接生成は避ける注記あり）。

### 2.3 `include()`・バージョン差・ISC 運用の要点

- **`include()` の相対パス解決**：include を書いたスクリプトの置かれたフォルダ基準で解決される（実機確認済み、2026-12-09）。共通 `.inc` の関数定義は `if (typeof 関数名 === 'undefined')` で囲み、二重 include に備える。
- **星座英語名の v25.1 以降の版差（重要）**：`ConstellationMgr.selectConstellation(englishName)` は **v25.1 以降、学名（Leo / Scorpius 等）ではなく通称（Lion / Scorpion 等）が正** である。ラテン名のまま残るのは 13 件（Andromeda、Sculptor、Bootes、Capricornus、Cassiopeia、Cepheus、Eridanus、Hercules、Lynx、Orion、Pegasus、Perseus、Phoenix）。`getConstellationsEnglishNames()` で実機一覧を動的取得する手もある。ISC は `ConstellationMgr.setFlagZodiac` の有無で v25 以降かどうかを機能検出する。
- **惑星・空画像・結果出力**：
  - 惑星移動は `core.selectObjectByName(name, true)` ＋ `core.moveToSelectedObject(duration)` ＋ `zoomTo`（`setTimeRate(0.0)` 後に移動するのが定型）。
  - 個別軌道はフラグではなく**軌道色**（黒 = 非表示）でトグルし、`SolarSystem.setFlagOrbits(true)` と組み合わせる。
  - 空画像は `core.loadSkyImage` / `core.removeSkyImage` / `StelSkyLayerMgr.showLayer`（相対パスには `scripts/` が前置される）。
  - 状態の詳細返却は `core.resetOutput` / `core.output` / `core.saveOutputAs` でユーザーディレクトリ直下へ保存する。
- **`scripts/direct` の 1 行制約**：サービス実装側に複数行禁止や文字数制限はないが、ISC 実運用コードには「複数行や `for` 等の制御構文を `direct` で送ると Stellarium がクラッシュする」との注記がある（25.4 実機での再現性は未確認）。制御構文や複数行処理は `.ssc` に置き、`direct` は 1 行に限定する。
- **利用区分（`availability`）**：`builtin`（常時利用可）／`plugin-bundled`（同梱プラグイン、有効化前提）／`plugin-conditional`（プラグイン状態依存）。

> 参照（詳細は SSKB を正本とする）：`docs/00-mental-model.md`、`docs/06-field-reference-interstellar-console.md`、`docs/09-remote-control-api.md`、`docs/12-data-formats-and-placement.md`（`sskb-ref/docs__00-mental-model.md`、`sskb-ref/docs__06-field-reference-interstellar-console.md`、`sskb-ref/docs__09-remote-control-api.md`、`sskb-ref/docs__12-data-formats-and-placement.md`）。

---

## 3. Remote Control API（HTTP 8090）

同梱プラグイン `RemoteControl` が QtWebApp の `HttpListener` で提供する平文 HTTP サーバーである。

### 3.1 有効化と `[RemoteControl]` 設定キー

自動起動には `config.ini` で以下の 2 箇所が必要である。

```ini
[plugins_load_at_startup]
RemoteControl = true

[RemoteControl]
autostart = true
port = 8090
```

| キー | 既定値 | 意味 |
| --- | --- | --- |
| `autostart` | `false` | プラグイン初期化時にサーバーを自動起動（セキュリティ上既定無効） |
| `use_password` | `false` | HTTP Basic 認証を有効化 |
| `password` | 空文字列 | 認証パスワード（`config.ini` に平文保存） |
| `enable_cors` | `false` | CORS ヘッダを付与 |
| `cors_origin` | 空文字列 | `Access-Control-Allow-Origin` の値 |
| `port` | `8090` | 待受ポート |
| `min_threads` | `1` | HTTP ワーカースレッド最小数 |
| `max_threads` | `30` | HTTP ワーカースレッド最大数 |

`port` / `password` / `use_password` / `enable_cors` / `cors_origin` の変更はサーバー再起動まで反映されない。Windows 実機で `GET /api/main/status`、`GET /api/scripts/status`、`GET /api/stelproperty/list`（828 件）の応答を確認済み（2026-12-09）。

### 3.2 認証と安全性の限界

- 認証は `use_password=true` の場合のみ有効。HTTP Basic 認証で、ユーザー名は空、期待値は `Basic ` + Base64(`":" + password`)。
- 静的 Web UI を含む全パスが対象だが、**`OPTIONS` リクエスト** は `enable_cors` の真偽にかかわらず認証なしで 204 プリフライト応答を返す。失敗時は 401。
- **TLS（暗号化）は無い**。パスワードは `config.ini` に平文保存され、Base64 資格情報は平文 HTTP 上で盗聴・再送可能。
- 既定（認証無効）では、到達可能な任意のクライアントが `scripts/direct` を含む全操作を実行できる。レート制限・アカウントロック・IP 制限は原典確認範囲に存在しない。
- **待受アドレスの範囲（localhost 限定か全インターフェースか）は原典未確認**。ファイアウォール等で到達範囲を制限し、`localhost` または閉じた LAN 内でのみ運用する。

### 3.3 共通仕様

- パス形式：`/api/<サービス名>/<操作名>`。登録サービスは 9 件（`main`、`objects`、`scripts`〔スクリプティング有効ビルドのみ〕、`simbad`、`stelaction`、`stelproperty`、`location`、`locationsearch`、`view`）。拡張サービス有無の全量は未確認。
- メソッドは `GET` / `POST` のみ（それ以外は 405）。パラメータは GET がクエリ文字列、POST が `application/x-www-form-urlencoded` 相当（JSON 本文は未使用）。
- 多くの業務エラー（実行中、未知プロパティ等）は HTTP ステータスではなく **本文 `error: ...`** で返る。成功時の単純応答は `ok` / `true` / `false`。
- 大きなスクリーンショット書き出し（例：10000x10000）中等、メインスレッド占有中は HTTP 応答自体が停止する（2026-12-09 実機確認）。

### 3.4 主要エンドポイント（v25.4 原典確認済み）

ISC が主に使う `main` / `scripts` を中心に、v25.4 原典確認済みの 4 サービスを整理する。

| サービス | メソッド・パス | 主なパラメータ | 応答 / 注意点 |
| --- | --- | --- | --- |
| **`main`** | `GET /api/main/status` | 任意 `actionId`, `propId` | JSON（`location`〔25.4 は `country` ではなく **`region`**〕、`time`、`selectioninfo`、`view.fov`）。実機確認済み |
| `main` | `GET /api/main/plugins` | なし | JSON（プラグイン ID → `loadAtStartup`, `loaded`, `info`） |
| `main` | `GET /api/main/view` / `POST /api/main/view` | `coord` / `j2000`, `jNow`, `altAz`, `az`, `alt`, `ref` | 視線方向ベクトルの取得・設定 |
| `main` | `POST /api/main/time` | `time`（JD）, `timerate`（JDay/sec） | `ok` または `error: ...`（スクリプトの倍率とは単位が異なる） |
| `main` | `POST /api/main/focus` | 任意 `target`, `position`, `mode` | 天体選択・フォーカス（`true` / `false`） |
| `main` | `POST /api/main/move` / `fov` / `window` | `x`,`y` / `fov` / `w`,`h` | 継続移動（1秒超で自動停止）、視野角、ウィンドウサイズ変更 |
| **`scripts`** | `POST /api/scripts/run` | `id`（`scripts/` からの相対パス） | `ok`（投入のみ。完了は `status` または出力ファイルで確認）。実行中は `error: a script is already running` |
| **`scripts`** | `POST /api/scripts/direct` | `code`（必須）, 任意 `useIncludes` | `ok` または `error: ...`。`useIncludes` の実効は未確認。安全側運用は 1 行のみ |
| `scripts` | `GET /api/scripts/status` | なし | JSON：`scriptIsRunning`, `runningScriptId` |
| `scripts` | `POST /api/scripts/stop` | なし | 常に `ok`（停止の即時性・確実性は保証されない） |
| `scripts` | `GET /api/scripts/list` / `info` | なし / `id`, 任意 `html` | ID 配列 / メタデータ JSON |
| `stelaction` | `GET /api/stelaction/list` / `POST do` | なし / `id` | アクション一覧 / 実行（終了系は予約後にエラー応答） |
| `stelproperty` | `GET /api/stelproperty/list` / `POST set` | なし / `id`, `value`（文字列） | 全件 828 件実機確認済み。単一 `get` は無し。複合型の変換・永続化有無は未確認 |

### 3.5 ※23.0 文書のみ確認のサービス（v25.4 原典未確認）

登録自体は v25.4 原典確認済みだが、操作詳細は公式 23.0 文書に拠るため、利用前に実機確認を要する。

- `objects`（`/api/objects/`）：`find`, `info`, `listobjecttypes`, `listobjectsbytype`
- `simbad`（`/api/simbad/`）：`lookup`
- `location`（`/api/location/`）：`list`, `countrylist`, `planetlist`, `planetimage`, `setlocationfields`（25.4 では `country`→`region` 変更の影響あり得る）
- `locationsearch`（`/api/locationsearch/`）：`search`, `nearby`
- `view`（`/api/view/`）：`listlandscape`, `landscapedescription/`, `listskyculture`, `skyculturedescription/`, `listprojection`, `projectiondescription`

> 参照（詳細は SSKB を正本とする）：`docs/09-remote-control-api.md`（`sskb-ref/docs__09-remote-control-api.md`）。

---

## 4. 設定とユーザーディレクトリ

### 4.1 OS 別ユーザーディレクトリと優先順位

| OS | 既定のユーザーディレクトリ |
| --- | --- |
| Windows | `%APPDATA%\Stellarium`（Roaming AppData 配下。実機確認済み） |
| macOS | `~/Library/Application Support/Stellarium`（ISC 配置実績あり） |
| Linux / その他 POSIX | `~/.stellarium`（原典確定のみ・SSKB 実機未確認） |

- 優先順位：起動オプション `-u` / `--user-dir` ＞ 環境変数 `STEL_USERDIR` ＞ 上記既定値。
- ファイル探索順：**ユーザーディレクトリ → インストールディレクトリ**（同名ファイルはユーザー側が優先）。インストールデータの探索には `STELLARIUM_DATA_ROOT` も使われる。

### 4.2 主なサブディレクトリ・ファイル

| パス | 用途 |
| --- | --- |
| `config.ini` | メイン設定ファイル（存在しなければ既定設定から自動生成） |
| `log.txt` | ログファイル（**起動のたびに切り詰め上書き**。バージョン確認にも使用） |
| `output.txt` | スクリプト出力（`main/use_separate_output_file=true` 時は `output-yyyymmdd-HHMMSS.txt`） |
| `scripts/` | `.ssc` / `.inc` 配置先（`scripts/run` の `id` はここからの相対パス） |
| `landscapes/<ID>/` | 地景（`landscape.ini` 必須） |
| `skycultures/<ID>/` | スカイカルチャ（`index.json` / `description.md`） |
| `modules/<プラグイン名>/` | 動的プラグイン（`lib<名前>.dll/.dylib/.so`）とプラグイン個別データ |
| `stars/hip_gaia3/` | 恒星カタログ（追加ダウンロード先） |
| `nebulae/default/` | DSO カタログとテクスチャの上書き先 |
| `textures/` / `data/` / `cache/` | 汎用テクスチャ / データ上書き / キャッシュフォールバック |

※ スクリーンショット保存先は `main/screenshot_dir`（未設定時は `~/Pictures/Stellarium`、`--screenshot-dir` が優先）。

### 4.3 `config.ini` の主要セクションとキー

既定設定はビルド時に `cmake/default_cfg.ini.cmake` から生成される。運用上重要な主なキーは以下のとおり（全キーの網羅ではない）。

| セクション | 主なキーと既定値・要点 |
| --- | --- |
| `[video]` | `fullscreen=true`, `screen_w=1024`, `screen_h=768`, `screen_number=0`, `viewport_effect=none`（球面鏡用は `sphericMirrorDistorter`）, `minimum_fps=18`, `maximum_fps=10000`, `multisampling=0` |
| `[main]` | `version`（手動編集不可）, `screenshot_dir`, `screenshot_format`, `screenshot_custom_size/width/height`, `restore_defaults=false`, `use_separate_output_file=false`, `network_cache_size=300` MB |
| `[localization]` | `sky_culture=modern`, `sky_locale=system`, `app_locale=system`（日本語化は `app_locale = ja`）, `time_display_format=system_default`, `date_display_format=yyyymmdd` |
| `[navigation]` | `startup_time_mode=Actual`（`Preset` 時は `preset_sky_time`）, `init_fov=60`, `viewing_mode=horizon`, `auto_move_duration=1.4` |
| `[viewing]` | 起動時表示フラグ（`flag_cardinal_points=true` 他は概ね `false`）, `moon_scale=4`, `constellation_art_intensity=0.45` |
| `[astro]` | `flag_stars/planets/nebula/milky_way/light_travel_time=true`, `flag_use_de430/de431=false` |
| `[landscape]` | `flag_landscape/fog/atmosphere=true`, `flag_landscape_sets_location=false` |
| `[projection]` | `type=ProjectionStereographic`, `viewportMask=none`, `flip_horz=false`, `flip_vert=false` |
| `[init_location]` | `location=auto`, `landscape_name=guereins` |
| `[gui]` | `screen_font_size=13`, `gui_font_size=13`, `selected_object_info=all`, `auto_hide_horizontal_toolbar=true`, `immediate_save_details=false` |
| `[plugins_load_at_startup]` | `プラグインID = true/false`（既定 `true`：`Oculars`, `Satellites`, `SolarSystemEditor`, `Exoplanets`, `MeteorShowers`, `Novae`, `FOV`〔正体未確認〕） |
| `[scripts]` | `startup_script=startup.ssc`, `flag_script_allow_write_absolute_path=false`, `flag_allow_screenshots_dir=false` |
| `[audio]` / `[proxy]` | `enabled=true`（`--no-audio` で無効化） / `host_name`, `port`, `user`, `password`, `type` |

### 4.4 `log.txt` と設定反映タイミング

- `log.txt` はユーザーディレクトリ直下（`-l` / `--log-file` で変更可）で、起動引数・バージョン・システム情報・探索パス・設定ファイルパス・Qt ログが記録される。過去ログは残らないため、不具合時は起動直後に確保する。
- `[plugins_load_at_startup]` の変更は**再起動が必須**。外部から `config.ini` を編集した場合の再読込機構は確認されていないため、運用上は「停止中に編集 → 再起動」を基本とする（実行中の状態変更はスクリプトまたは Remote Control 経由）。

> 参照（詳細は SSKB を正本とする）：`docs/10-config-and-user-directory.md`（`sskb-ref/docs__10-config-and-user-directory.md`）。

---

## 5. 起動と CLI

引数は `--option value` / `--option=value` の両形式に対応し、`--` 以降は解釈されない。環境変数 `STEL_OPTS` で空白区切りオプションを追加できるが、`-u` / `--user-dir` と `--scale-gui` は `STEL_OPTS` 処理より前に評価されるため環境変数経由では効かない。

| オプション | 引数 | 意味 |
| --- | --- | --- |
| `-v` / `--version`, `-h` / `--help` | なし | バージョン・ヘルプ表示して終了 |
| `-c` / `--config-file` | ファイル名 | 設定ファイル変更（既定 `config.ini`） |
| `-l` / `--log-file` | ファイル名／パス | ログファイル変更 |
| `-u` / `--user-dir` | ディレクトリ | ユーザーディレクトリ変更（`STEL_USERDIR` より優先） |
| `-f` / `--full-screen` | `yes` / `no` 等 | `video/fullscreen` 上書き（`y/true/t/on/1`、`n/false/f/off/0` 可） |
| `--screenshot-dir` | ディレクトリ | スクリーンショット保存先の上書き |
| `--startup-script` | スクリプト名 | 起動スクリプト指定（その起動限り優先。絶対パス可否は未確認） |
| `--home-planet` / `--longitude` / `--latitude` / `--altitude` / `--landscape` | 各種値 | 観測惑星・位置・地景指定（`[location_run_once]` へ書き込まれる副作用あり） |
| `--list-landscapes` | なし | 有効な地景 ID 一覧を表示して終了 |
| `--sky-date` / `--sky-time` | `yyyymmdd` / `hh:mm:ss` | 起動時の日時（`startup_time_mode=preset` 等へ書き換わる副作用あり） |
| `--fov` / `--projection-type` | 度 / 識別子 | 初期視野角・投影法の上書き |
| `--restore-defaults` | なし | `config.ini` を `.old` 退避して既定値で起動 |
| `--scale-gui` / `-G` / `--gui-css` | 倍率 / スタイル名 | GUI スケール・配色 CSS |
| `-C` / `--opengl-compat`, `-L` / `--low-graphics`, `--single-buffer` | なし | OpenGL / 描画モード制御 |
| `--no-audio` | なし | 音声無効化（ヘルプ未掲載だが実装あり） |
| `-d` / `--dump-opengl-details`, `--dump-fontinfo` | なし | デバッグ情報出力 |
| `-F` / `--no-screensaver`, `-m` / `--mesa-mode`, `-S` / `--spout` | なし / 各種 | Windows 専用（`-a` / `-9` / `--angle-*` は Qt 6 未満のみ） |

- **解像度を直接指定する起動オプションは無い**（`config.ini` の `[video] screen_w` / `screen_h` または実行中 `POST /api/main/window` を使う）。
- **macOS**：`.ssc` ファイルのオープンイベントも起動スクリプトとして扱われる。
- **ユーザーディレクトリ分離**：`-u` と `-c` の組み合わせで、本番と検証・ベンチマーク環境を分離できる。
- **自動実行の型**：(1) `--startup-script` で初期化後に Remote Control で操作、(2) `autostart=true` で起動済み Stellarium に外部接続して `scripts/run` 等で操作（ISC と SSKB 自動検証の方式）。
- 起動オプション全般は SSKB では実機未検証（起動済み Stellarium へ接続する検証方式のため）。

> 参照（詳細は SSKB を正本とする）：`docs/11-startup-and-cli.md`（`sskb-ref/docs__11-startup-and-cli.md`）。

---

## 6. データ形式と配置

追加・改変データは原則としてユーザーディレクトリ側の同構造へ配置する（ユーザー側優先）。

| 種別 | 配置パス | 主な形式・要点 |
| --- | --- | --- |
| **地景** | `landscapes/<id>/landscape.ini` | `type` は `polygonal` / `spherical` / `fisheye` / `old_style` の4種。`[landscape]` と任意 `[location]`。同梱16 ID（`armintxe_cave`, `garching`, `geneva`, `grossmugl`, `guereins`, `hurricane`, `jupiter`, `mars`, `moon`, `neptune`, `ocean`, `saturn`, `sun`, `trees`, `uranus`, `zero`） |
| **スカイカルチャ** | `skycultures/<id>/` | v25.1 で形式刷新。`index.json`（`constellations[]`, `asterisms[]`, `edges*`, `common_names`, `zodiac`）＋ `description.md` ＋ `illustrations/`。既定は `modern`（`western` は同梱に不在）。頻繁なスクリプト切替は性能を落とすため `config.ini` 指定を推奨 |
| **恒星カタログ** | `stars/hip_gaia3/` | v25.1 で Hipparcos＋Gaia DR3 系へ移行（`stars/default/` ではない）。`starsConfig.json` と `stars_0`〜`stars_8` 階層ファイル（既定は `0`〜`3` 有効、`4`〜`8` は追加 DL） |
| **DSO カタログ** | `nebulae/default/` | `catalog.txt`（編集用）、`catalog.dat`（gzip バイナリ）、`names.dat`、`textures.json`、`outlines.dat`、`discovery.dat` |
| **その他データ / 暦** | `data/`、`ephem/` | `ssystem_major.ini` 等。追加惑星暦 DE430 / DE431 / DE440 / DE441 は `ephem/` または `[astro] de430_path` 等で指定 |
| **スクリプト・画像** | `scripts/` | `include()` は呼び出し元フォルダ基準（実機確認済み）。空画像（`loadSkyImage`）相対パスは `scripts/` 前置。画像・音声・動画の実ファイル配置詳細や対応形式は一部**未確認** |
| **日本語化** | `translations/<domain>/<lang>.qm` | `config.ini` は `[localization] app_locale = ja`（`app_language` キーは存在しない）。`sky_locale` の独立効果、ユーザー側 `translations/` の上書き可否、日本語表示・出力ファイルの文字コードは**未確認** |

> 参照（詳細は SSKB を正本とする）：`docs/12-data-formats-and-placement.md`（`sskb-ref/docs__12-data-formats-and-placement.md`）。

---

## 7. プラグイン・投影方式・ドーム運用・ショートカット（要点）

### 7.1 同梱プラグイン（30 件）

- `plugins/` 配下は 30 ディレクトリ。`CMakeLists.txt` ビルド既定値 `0` は 4 件（`HelloStelModule`, `SimpleDrawLine`, `Oculus`, `Vts`）、残り 26 件が既定 `1`（`RemoteControl` はスクリプティング有効時のみ `1`）。標準配布パッケージに 26 件すべてが含まれるかは未確認。
- スクリプト API 索引に収録済みのプラグインは **12 件**：`ArchaeoLines`、`Calendars`、`EquationOfTime`、`Exoplanets`、`MeteorShowers`、`NavStars`、`Observability`、`Oculars`、`Pulsars`、`Quasars`、`Satellites`、`TelescopeControl`。

| 区分 | プラグイン ID（件数） |
| --- | --- |
| 既定ビルド `1`（スクリプト API 索引収録・12 件） | `ArchaeoLines`、`Calendars`、`EquationOfTime`、`Exoplanets`、`MeteorShowers`、`NavStars`、`Observability`、`Oculars`、`Pulsars`、`Quasars`、`Satellites`、`TelescopeControl` |
| 既定ビルド `1`（API 索引外・13 件） | `AngleMeasure`、`LensDistortionEstimator`、`MosaicCamera`、`NebulaTextures`、`Novae`、`OnlineQueries`、`PointerCoordinates`、`RemoteSync`、`Scenery3d`、`SkyCultureMaker`、`SolarSystemEditor`、`Supernovae`、`TextUserInterface` |
| 条件付き `1`（1 件） | `RemoteControl`（スクリプティング有効時のみ既定 `1`） |
| 既定ビルド `0`（デモ／特殊・4 件） | `HelloStelModule`、`SimpleDrawLine`、`Oculus`、`Vts` |

- 有効化は GUI（`F2` → Plugins → Load at startup）または `config.ini` の `[plugins_load_at_startup]` を編集して再起動。状態は `GET /api/main/plugins` で確認可能。無効時のスクリプト API エラー形式は未確認。

### 7.2 投影方式（12 種）とドーム運用

識別子は `StelCore::ProjectionType` の列挙名を用いる（小文字 `fisheye` 等は正式識別子ではない）。

| 識別子 | 表示名 | 備考 |
| --- | --- | --- |
| `ProjectionPerspective` | Perspective | 透視投影 |
| `ProjectionStereographic` | Stereographic | 既定値（`config.ini`） |
| `ProjectionFisheye` | Fish-eye | 全天周・ドーム投影で主に使用 |
| `ProjectionOrthographic` | Orthographic | 正射投影 |
| `ProjectionEqualArea` | Equal Area | 正積投影 |
| `ProjectionHammer` | Hammer-Aitoff | 全天楕円投影 |
| `ProjectionMollweide` | Mollweide | ガイド原稿の列挙に欠落があるがコードに存在 |
| `ProjectionSinusoidal` | Sinusoidal | 正弦波投影 |
| `ProjectionMercator` | Mercator | メルカトル投影 |
| `ProjectionMiller` | Miller cylindrical | ミラー図法 |
| `ProjectionCylinder` | Cylinder | 円筒投影 |
| `ProjectionCylinderFill` | Equirectangular | 視野角 **180°固定**（スクリプト API 実機受理は未確認） |

- スクリプト指定は `core.setProjectionMode(...)`、`config.ini` は `[projection] type`、CLI は `--projection-type`。
- **ドーム運用**：魚眼投影は `ProjectionFisheye`、`viewportMask`（`none` / `disk`）、`[video] fullscreen=true` / `screen_number` などを組み合わせる。球面鏡ドームではさらに `[video] viewport_effect = sphericMirrorDistorter` と `[spheric_mirror]`（`dome_radius`, `mirror_position_*`, `mirror_radius` 等）を使用する。

### 7.3 主要ショートカット（`stelaction/do` と同一操作単位）

| 区分 | 主なキー |
| --- | --- |
| ウィンドウ・基本 | `F1` ヘルプ / `F2` 設定 / `F3`・`Ctrl+F` 検索 / `F4` 空と表示 / `F5` 日時 / `F6` 場所 / `F7` ショートカット / `F10` 天文計算 / `F11` フルスクリーン / `F12` スクリプトコンソール / `Ctrl+T` GUI 切替 / `Ctrl+N` 夜間モード / `Ctrl+S` スクショ / `Ctrl+Q` 終了 |
| 時刻・スクリプト | `J`/`L` 時間速度増減 / `K` 通常速度 / `7` 停止 / `8` 現在時刻 / `0` 反転 / `=`・`-` ±1日 / `]`・`[` ±7日 / `Ctrl+D, P/R/S` スクリプト一時停止・再開・停止 |
| 表示・視点 | `C` 星座線 / `V` 星座名 / `R` 星座絵 / `B` 境界 / `A` 大気 / `G` 地面 / `F` 霧 / `Q` 方位点 / `S` 恒星 / `P` 惑星 / `O` 軌道 / `M` 天の川 / `Space` 中心化 / `T` 追尾 / `/`・`\` ズーム / `Ctrl+Alt+1`〜`0` 視野角段階 |

※ ショートカットの変更可否と保存先は未確認。

> 参照（詳細は SSKB を正本とする）：`docs/13-plugins-projection-shortcuts.md`（`sskb-ref/docs__13-plugins-projection-shortcuts.md`）。

---

## 8. ライセンス

| 対象 | ライセンス | 備考 |
| --- | --- | --- |
| **Stellarium 本体（v25.4）** | **`GPL-2.0-or-later`** | 公式リポジトリタグ `v25.4` の `COPYING`（GPL Version 2 全文）および主要ソースヘッダに基づく |
| **SSKB** | **`GPL-2.0-or-later`** | 2026-12-09 確定。Stellarium 本体の派生物ではなく独立した文書・ツールだが、対象ソフトと同一条件で利用・再配布するため選択。文書・`data/`・`examples/`・`tools/` 全般に適用（外部引用資料そのものの権利は各権利者に帰属） |

> 参照（詳細は SSKB を正本とする）：`README.md`「ライセンス」節（`sskb-ref/README.md`）。
