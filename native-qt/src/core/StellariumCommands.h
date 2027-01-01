#pragma once

#include <QMap>
#include <QString>
#include <QStringList>
#include <QVector>

namespace isc::commands {

// objects_*.txt / list_fov-circular.txt の 1 要素
struct ObjectListEntry {
    QString label;
    QString target;
    bool isSpacer = false;
};

// GET /api/main/status の selectioninfo（HTML）をプレーンテキストへ整形する
// misato-gui.tcl の get_object_data_from_stellarium_and_set（67文字の横線・主要ギリシャ文字置換）に準拠
QString formatSelectionInfoHtml(const QString &html);

// objects_*.txt / list_fov-circular.txt のテキスト内容をボタン定義一覧へ変換する
// コメント行（# 始まり）および空行を無視し、2列以上なら「表示名,送信値」、単一「-」はスペーサとする
QVector<ObjectListEntry> parseObjectListText(const QString &content);

// データファイル（objects_*.txt, list_fov-circular.txt, _tmp_starLabels.isc.txt 等）の探索ディレクトリ一覧
QStringList buildDataFileSearchPaths(const QString &ioDirectory, const QString &scriptDir);

// 探索ディレクトリ一覧から最初に見つかった実在ファイルパスを返す（見つからない場合は空文字列）
QString resolveDataFile(const QString &fileName, const QStringList &searchDirs);

// UTF-8 テキストファイルとして objects_*.txt 等を読み込む
bool loadObjectListFile(const QString &filePath, QVector<ObjectListEntry> *outEntries);

// _tmp_starLabels.isc.txt などの「キー,値」CSV テキストをマップへ変換する
QMap<QString, QString> parseKeyValueCsv(const QString &content);

// 星個別ラベルのグループ名からキー一覧を返す
// 対応グループ: solarsystem, spring, summer, autumn, winter, fixedstars
QStringList starLabelGroupKeys(const QString &groupName);

// _tmp_starLabels.isc.txt のラベル ID マップから LabelMgr.setLabelShow 命令列を生成する
QStringList buildStarLabelCommands(const QMap<QString, QString> &labelIds,
                                   const QStringList &starKeys,
                                   bool show,
                                   const QString &appLanguage);

// Stellarium v25.1 以降向けに星座ネイティブ名を英語名へ変換する（未登録時は入力をそのまま返す）
QString constellationEnglishName(const QString &nativeName);

// 星座選択/解除の direct 命令列を生成する（v25 以降は英語名へ変換、Bootes は Boötes も併送）
QStringList buildConstellationCommands(const QStringList &nativeNames,
                                       bool select,
                                       int majorVersion = 25);

// アステリズム選択/解除の direct 命令列を生成する
QStringList buildAsterismCommands(const QString &asterismName, bool select);

// 天体選択の direct 命令を生成する
QString buildSelectObjectCommand(const QString &objectName);

// 日時設定（local）の direct 命令を生成する
QString buildSetDateCommand(const QString &isoDateTime);

// 観測地設定の direct 命令を生成する
QString buildSetObserverLocationCommand(const QString &lon,
                                        const QString &lat,
                                        const QString &alt,
                                        const QString &planet);

// 高度・方位角移動の direct 命令を生成する（高度 [0, 90] クランプ、89.99999 上限、方位角 [0, 360) ラップ）
QString buildMoveToAltAziCommand(double alt, double az, double duration = 0.0);

// DSO カタログフィルタ（NGC=1, IC=2, M=4）のビットマスク命令を生成する
QString buildCatalogFilterCommand(bool ngc, bool ic, bool messier);

// アプリ言語切替の命令列を生成する（KANA は ja_JP に変換、Dome モードで言語変化時は updateCardinal.ssc を追加）
QStringList buildAppLanguageCommands(const QString &selectedLang,
                                     bool isDomeMode,
                                     const QString &previousSentLang,
                                     QString *outEffectiveLang = nullptr);

// GUI & Info of Screen（Off / GUI / INFO1 / 2 / 3）の direct 命令列を生成する
QStringList buildGuiInfoCommands(const QString &mode);

// DSO 移動&ズーム（度）の命令列を生成する
QStringList buildDsoZoomCommands(const QString &fovLabel, bool isDomeMode);

// 各グループの「初期値」ボタンに対応する命令列
QStringList buildResetConstellationCommands();
QStringList buildResetSolarSystemCommands(int initMoonScale = 4, int initSunScale = 4);
QStringList buildResetGridLinesCommands();
QStringList buildInitAllCommands(bool isDomeMode);

// 数値調整ヘルパー（Tcl 版と同等のクランプ・ラップ・ステップ計算）
double adjustClamped(double current, double delta, double minVal, double maxVal);
double adjustMultiplied(double current, double factor, double minVal, double maxVal);
double wrapLongitude(double value);
double wrapAzimuth(double value);
double stepMinFps(double current, double delta);

// URL（http:// または https:// 始まり）か判定する
bool isHttpUrl(const QString &input);

} // namespace isc::commands
