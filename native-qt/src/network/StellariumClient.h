#pragma once

#include <QByteArray>
#include <QNetworkAccessManager>
#include <QObject>
#include <QQueue>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <functional>

namespace isc {

// GET /api/main/status から抽出した要約情報
struct MainStatusSummary {
    bool valid = false;
    QString localTime;
    QString utcTime;
    QString locationName;
    QString planet;
    bool hasLocationCoords = false;
    double latitude = 0.0;
    double longitude = 0.0;
    double altitude = 0.0;
    QString selectedObjectTitle;
    QString selectionInfoHtml;
    QString selectionInfoPlain;
    QString rawJson;
    QString parseError;
};

// ネットワーク通信なしで検証できる URL・フォームエンコード生成ユーティリティ
namespace stellarium {

QUrl buildBaseUrl(const QString &host, quint16 port);
QUrl buildStatusUrl(const QString &host, quint16 port);
QUrl buildRunScriptUrl(const QString &host, quint16 port);
QUrl buildDirectScriptUrl(const QString &host, quint16 port);

// application/x-www-form-urlencoded 形式で 1 フィールドをエンコードする
QByteArray encodeFormField(const QString &key, const QString &value);

// scripts/run 用ボディ（id=<scriptDir>/<file>.ssc）
QByteArray buildRunScriptBody(const QString &scriptDir, const QString &scriptFile);

// scripts/direct 用ボディ（code=<1行>）
QByteArray buildDirectScriptBody(const QString &codeLine);

// direct 送信用 1 行チェック（空文字や複数行入力を拒否する）
bool validateDirectCodeLine(const QString &code, QString *errorReason);

// 末尾が .ssc（大文字小文字を区別しない）か判定する
bool isScriptFileName(const QString &input);

// /api/main/status の JSON 応答を要約構造体へ変換する
MainStatusSummary parseMainStatusJson(const QByteArray &jsonBytes);

} // namespace stellarium

// Stellarium RemoteControl API（既定 http://localhost:8090）の非同期クライアント
class StellariumClient : public QObject {
    Q_OBJECT

public:
    static constexpr int kDefaultTimeoutMs = 5000;

    explicit StellariumClient(QObject *parent = nullptr);

    void setConnection(const QString &host, quint16 port, const QString &scriptDir);
    QString host() const { return host_; }
    quint16 port() const { return port_; }
    QString scriptDir() const { return scriptDir_; }
    QUrl baseUrl() const;

    // 非同期 API 呼び出し
    void fetchMainStatus();
    // 日時 GUI 等の周期ポーリング用（ログを汚さず statusPolled / statusPollFailed のみ発火）
    void fetchMainStatusSilent();
    // ISC Info Server（8091 等）からファイル内容を GET する
    void fetchInfoServerFile(quint16 infoServerPort,
                             const QString &fileName,
                             QObject *receiver,
                             std::function<void(bool ok, const QString &body, const QString &error)> callback);
    void runScript(const QString &scriptFile);
    void sendDirectCode(const QString &codeLine);
    // 複数行を 1 行ずつ順番に送信する（送信前に全行を検証）
    void sendDirectLines(const QStringList &lines);
    // .ssc ファイル名（scripts/run）と direct 1 行（scripts/direct）の混在列を直列送信する
    void sendCommands(const QStringList &commands);

signals:
    void statusReceived(const isc::MainStatusSummary &summary);
    void statusPolled(const isc::MainStatusSummary &summary);
    void statusPollFailed(const QString &errorMessage);
    void scriptResponseReceived(const QString &context, const QString &responseText);
    void requestFailed(const QString &context, const QString &errorMessage);
    void logMessage(const QString &message);

private:
    struct QueuedCommand {
        bool isScript = false;
        QString payload;
    };

    void sendNextQueuedCommand();
    void postForm(const QUrl &url,
                  const QByteArray &body,
                  const QString &context,
                  bool continueCommandQueue);

    QNetworkAccessManager manager_;
    QString host_ = QStringLiteral("localhost");
    quint16 port_ = 8090;
    QString scriptDir_ = QStringLiteral("interstellar-console");
    QQueue<QueuedCommand> commandQueue_;
    bool commandQueueInFlight_ = false;
    bool statusPollInFlight_ = false;
};

} // namespace isc
