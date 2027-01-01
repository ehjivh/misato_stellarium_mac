#include "network/StellariumClient.h"
#include "core/DateMediaCommands.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QRegularExpression>

namespace isc {
namespace stellarium {
namespace {

QString normalizeHostForUrl(const QString &rawHost)
{
    QString host = rawHost.trimmed();
    if (host.startsWith(QLatin1String("http://"), Qt::CaseInsensitive)) {
        host = host.mid(7);
    } else if (host.startsWith(QLatin1String("https://"), Qt::CaseInsensitive)) {
        host = host.mid(8);
    }
    const int slashIdx = host.indexOf(QLatin1Char('/'));
    if (slashIdx >= 0) {
        host = host.left(slashIdx);
    }
    if (host.isEmpty()) {
        host = QStringLiteral("localhost");
    }
    return host;
}

QString stripHtmlToPlainText(const QString &html)
{
    QString text = html;
    static const QRegularExpression brRegex(QStringLiteral(R"(<br\s*/?>)"),
                                            QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression headingEndRegex(QStringLiteral(R"(</h[0-9]>)"),
                                                    QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression tagRegex(QStringLiteral(R"(<[^>]+>)"));

    text.replace(brRegex, QStringLiteral("\n"));
    text.replace(headingEndRegex, QStringLiteral("\n"));
    text.replace(QLatin1String("<sup>"), QLatin1String("^"), Qt::CaseInsensitive);
    text.replace(QLatin1String("<sub>"), QLatin1String("_"), Qt::CaseInsensitive);
    text.remove(tagRegex);
    text.replace(QLatin1String("&nbsp;"), QLatin1String(" "));
    text.replace(QLatin1String("&lt;"), QLatin1String("<"));
    text.replace(QLatin1String("&gt;"), QLatin1String(">"));
    text.replace(QLatin1String("&amp;"), QLatin1String("&"));
    text.replace(QLatin1String("&quot;"), QLatin1String("\""));
    return text.trimmed();
}

} // namespace

QUrl buildBaseUrl(const QString &host, quint16 port)
{
    QUrl url;
    url.setScheme(QStringLiteral("http"));
    url.setHost(normalizeHostForUrl(host));
    url.setPort(static_cast<int>(port));
    return url;
}

QUrl buildStatusUrl(const QString &host, quint16 port)
{
    QUrl url = buildBaseUrl(host, port);
    url.setPath(QStringLiteral("/api/main/status"));
    return url;
}

QUrl buildRunScriptUrl(const QString &host, quint16 port)
{
    QUrl url = buildBaseUrl(host, port);
    url.setPath(QStringLiteral("/api/scripts/run"));
    return url;
}

QUrl buildDirectScriptUrl(const QString &host, quint16 port)
{
    QUrl url = buildBaseUrl(host, port);
    url.setPath(QStringLiteral("/api/scripts/direct"));
    return url;
}

QByteArray encodeFormField(const QString &key, const QString &value)
{
    // Tcl 版の送信形式に合わせる: Stellarium の RemoteControl は
    // id のスラッシュや code の括弧・引用符をパーセントエンコードすると
    // 解釈できない（wrong id / HTTP 400）。区切り文字（& = + %）と
    // 空白・非ASCIIのみを %XX に変換し、/ ( ) ' " ; , : はそのまま送る
    const QByteArray keepRaw("/()'\";,:");
    const QByteArray encodedKey = QUrl::toPercentEncoding(key);
    const QByteArray encodedValue = QUrl::toPercentEncoding(value, keepRaw);
    return encodedKey + '=' + encodedValue;
}

QByteArray buildRunScriptBody(const QString &scriptDir, const QString &scriptFile)
{
    QString trimmedDir = scriptDir.trimmed();
    while (trimmedDir.endsWith(QLatin1Char('/'))) {
        trimmedDir.chop(1);
    }
    QString trimmedFile = scriptFile.trimmed();
    while (trimmedFile.startsWith(QLatin1Char('/'))) {
        trimmedFile.remove(0, 1);
    }

    QString scriptId = trimmedFile;
    if (!trimmedDir.isEmpty() && !trimmedFile.contains(QLatin1Char('/'))) {
        scriptId = trimmedDir + QLatin1Char('/') + trimmedFile;
    }
    return encodeFormField(QStringLiteral("id"), scriptId);
}

QByteArray buildDirectScriptBody(const QString &codeLine)
{
    return encodeFormField(QStringLiteral("code"), codeLine);
}

bool validateDirectCodeLine(const QString &code, QString *errorReason)
{
    if (code.trimmed().isEmpty()) {
        if (errorReason) {
            *errorReason = QStringLiteral("送信内容が空です。");
        }
        return false;
    }
    if (code.contains(QLatin1Char('\n')) || code.contains(QLatin1Char('\r'))) {
        if (errorReason) {
            *errorReason = QStringLiteral("複数行の direct 送信は Stellarium がクラッシュする恐れがあるため拒否しました。1行ずつ送信してください。");
        }
        return false;
    }
    return true;
}

bool isScriptFileName(const QString &input)
{
    return input.trimmed().endsWith(QLatin1String(".ssc"), Qt::CaseInsensitive);
}

MainStatusSummary parseMainStatusJson(const QByteArray &jsonBytes)
{
    MainStatusSummary summary;
    summary.rawJson = QString::fromUtf8(jsonBytes);

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(jsonBytes, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        summary.parseError = QStringLiteral("status JSON の解析に失敗しました: %1").arg(parseError.errorString());
        return summary;
    }

    const QJsonObject root = doc.object();
    const QJsonObject timeObj = root.value(QStringLiteral("time")).toObject();
    summary.localTime = timeObj.value(QStringLiteral("local")).toString();
    summary.utcTime = timeObj.value(QStringLiteral("utc")).toString();

    const QJsonObject locObj = root.value(QStringLiteral("location")).toObject();
    summary.locationName = locObj.value(QStringLiteral("name")).toString();
    summary.planet = locObj.value(QStringLiteral("planet")).toString();
    if (locObj.contains(QStringLiteral("latitude"))
        && locObj.contains(QStringLiteral("longitude"))
        && locObj.contains(QStringLiteral("altitude"))) {
        summary.hasLocationCoords = true;
        summary.latitude = locObj.value(QStringLiteral("latitude")).toDouble();
        summary.longitude = locObj.value(QStringLiteral("longitude")).toDouble();
        summary.altitude = locObj.value(QStringLiteral("altitude")).toDouble();
    }

    const QString selectionHtml = root.value(QStringLiteral("selectioninfo")).toString();
    summary.selectionInfoHtml = selectionHtml;
    summary.selectionInfoPlain = stripHtmlToPlainText(selectionHtml);
    if (!summary.selectionInfoPlain.isEmpty()) {
        const QStringList lines = summary.selectionInfoPlain.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        if (!lines.isEmpty()) {
            summary.selectedObjectTitle = lines.first().trimmed();
        }
    }

    summary.valid = true;
    return summary;
}

} // namespace stellarium

StellariumClient::StellariumClient(QObject *parent)
    : QObject(parent)
{
}

void StellariumClient::setConnection(const QString &host, quint16 port, const QString &scriptDir)
{
    const QString trimmedHost = host.trimmed();
    host_ = trimmedHost.isEmpty() ? QStringLiteral("localhost") : trimmedHost;
    port_ = port == 0 ? 8090 : port;
    scriptDir_ = scriptDir.trimmed();
}

QUrl StellariumClient::baseUrl() const
{
    return stellarium::buildBaseUrl(host_, port_);
}

void StellariumClient::fetchMainStatus()
{
    const QUrl url = stellarium::buildStatusUrl(host_, port_);
    QNetworkRequest request(url);
    request.setTransferTimeout(kDefaultTimeoutMs);

    emit logMessage(QStringLiteral("送信 GET %1").arg(url.toString()));

    QNetworkReply *reply = manager_.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        const QByteArray payload = reply->readAll();
        const int httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto netErr = reply->error();
        const QString errStr = reply->errorString();
        reply->deleteLater();

        if (netErr != QNetworkReply::NoError) {
            const QString msg = QStringLiteral("main/status 取得失敗: %1").arg(errStr);
            emit logMessage(msg);
            emit requestFailed(QStringLiteral("main/status"), msg);
            return;
        }

        MainStatusSummary summary = stellarium::parseMainStatusJson(payload);
        if (!summary.valid) {
            const QString msg = QStringLiteral("main/status 応答エラー (HTTP %1): %2")
                                    .arg(httpStatus)
                                    .arg(summary.parseError);
            emit logMessage(msg);
            emit requestFailed(QStringLiteral("main/status"), msg);
            return;
        }

        QString brief = QStringLiteral("受信 main/status (HTTP %1)").arg(httpStatus);
        if (!summary.localTime.isEmpty()) {
            brief += QStringLiteral(" / 時刻: %1").arg(summary.localTime);
        }
        if (!summary.selectedObjectTitle.isEmpty()) {
            brief += QStringLiteral(" / 選択: %1").arg(summary.selectedObjectTitle);
        }
        emit logMessage(brief);
        emit statusReceived(summary);
    });
}

void StellariumClient::fetchMainStatusSilent()
{
    if (statusPollInFlight_) {
        return;
    }
    statusPollInFlight_ = true;

    const QUrl url = stellarium::buildStatusUrl(host_, port_);
    QNetworkRequest request(url);
    request.setTransferTimeout(kDefaultTimeoutMs);

    QNetworkReply *reply = manager_.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        statusPollInFlight_ = false;
        const QByteArray payload = reply->readAll();
        const int httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto netErr = reply->error();
        const QString errStr = reply->errorString();
        reply->deleteLater();

        if (netErr != QNetworkReply::NoError) {
            emit statusPollFailed(QStringLiteral("main/status 取得失敗: %1").arg(errStr));
            return;
        }

        const MainStatusSummary summary = stellarium::parseMainStatusJson(payload);
        if (!summary.valid) {
            emit statusPollFailed(QStringLiteral("main/status 応答エラー (HTTP %1): %2")
                                      .arg(httpStatus)
                                      .arg(summary.parseError));
            return;
        }

        emit statusPolled(summary);
    });
}

void StellariumClient::fetchInfoServerFile(
    quint16 infoServerPort,
    const QString &fileName,
    QObject *receiver,
    std::function<void(bool ok, const QString &body, const QString &error)> callback)
{
    const QUrl url = datemedia::buildInfoServerFileUrl(host_, infoServerPort, fileName);
    QNetworkRequest request(url);
    request.setTransferTimeout(kDefaultTimeoutMs);

    QPointer<QObject> guard(receiver);
    QNetworkReply *reply = manager_.get(request);
    connect(reply, &QNetworkReply::finished, this, [reply, url, guard, callback]() {
        const QByteArray payload = reply->readAll();
        const int httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto netErr = reply->error();
        const QString errStr = reply->errorString();
        reply->deleteLater();

        if (guard.isNull() || !callback) {
            return;
        }
        if (netErr != QNetworkReply::NoError) {
            callback(false,
                     QString(),
                     QStringLiteral("GET %1 失敗 (HTTP %2): %3")
                         .arg(url.toString())
                         .arg(httpStatus)
                         .arg(errStr));
            return;
        }
        if (httpStatus < 200 || httpStatus >= 300) {
            callback(false,
                     QString(),
                     QStringLiteral("GET %1 失敗 (HTTP %2)").arg(url.toString()).arg(httpStatus));
            return;
        }
        callback(true, QString::fromUtf8(payload), QString());
    });
}

void StellariumClient::runScript(const QString &scriptFile)
{
    const QString trimmed = scriptFile.trimmed();
    if (trimmed.isEmpty()) {
        const QString msg = QStringLiteral("スクリプト名が空です。");
        emit logMessage(msg);
        emit requestFailed(QStringLiteral("scripts/run"), msg);
        return;
    }

    const QUrl url = stellarium::buildRunScriptUrl(host_, port_);
    const QByteArray body = stellarium::buildRunScriptBody(scriptDir_, trimmed);
    const QString context = QStringLiteral("scripts/run %1").arg(trimmed);
    emit logMessage(QStringLiteral("送信 POST %1 (%2)").arg(url.toString(), QString::fromUtf8(body)));
    postForm(url, body, context, false);
}

void StellariumClient::sendDirectCode(const QString &codeLine)
{
    QString errorReason;
    if (!stellarium::validateDirectCodeLine(codeLine, &errorReason)) {
        emit logMessage(QStringLiteral("送信拒否: %1").arg(errorReason));
        emit requestFailed(QStringLiteral("scripts/direct"), errorReason);
        return;
    }

    const QString trimmed = codeLine.trimmed();
    const QUrl url = stellarium::buildDirectScriptUrl(host_, port_);
    const QByteArray body = stellarium::buildDirectScriptBody(trimmed);
    const QString context = QStringLiteral("scripts/direct %1").arg(trimmed);
    emit logMessage(QStringLiteral("送信 POST %1 (%2)").arg(url.toString(), trimmed));
    postForm(url, body, context, false);
}

void StellariumClient::sendDirectLines(const QStringList &lines)
{
    QStringList validated;
    validated.reserve(lines.size());
    for (const QString &line : lines) {
        QString errorReason;
        if (!stellarium::validateDirectCodeLine(line, &errorReason)) {
            emit logMessage(QStringLiteral("送信拒否: %1").arg(errorReason));
            emit requestFailed(QStringLiteral("scripts/direct"), errorReason);
            return;
        }
        validated.append(line.trimmed());
    }

    if (validated.isEmpty()) {
        return;
    }

    for (const QString &line : validated) {
        commandQueue_.enqueue({false, line});
    }
    if (!commandQueueInFlight_) {
        sendNextQueuedCommand();
    }
}

void StellariumClient::sendCommands(const QStringList &commands)
{
    QVector<QueuedCommand> validated;
    validated.reserve(commands.size());
    for (const QString &raw : commands) {
        const QString trimmed = raw.trimmed();
        if (trimmed.isEmpty()) {
            const QString msg = QStringLiteral("送信内容が空です。");
            emit logMessage(QStringLiteral("送信拒否: %1").arg(msg));
            emit requestFailed(QStringLiteral("scripts/queue"), msg);
            return;
        }
        if (stellarium::isScriptFileName(trimmed)) {
            validated.append({true, trimmed});
        } else {
            QString errorReason;
            if (!stellarium::validateDirectCodeLine(trimmed, &errorReason)) {
                emit logMessage(QStringLiteral("送信拒否: %1").arg(errorReason));
                emit requestFailed(QStringLiteral("scripts/direct"), errorReason);
                return;
            }
            validated.append({false, trimmed});
        }
    }

    if (validated.isEmpty()) {
        return;
    }

    for (const QueuedCommand &cmd : validated) {
        commandQueue_.enqueue(cmd);
    }
    if (!commandQueueInFlight_) {
        sendNextQueuedCommand();
    }
}

void StellariumClient::sendNextQueuedCommand()
{
    if (commandQueue_.isEmpty()) {
        commandQueueInFlight_ = false;
        return;
    }

    commandQueueInFlight_ = true;
    const QueuedCommand cmd = commandQueue_.dequeue();
    if (cmd.isScript) {
        const QUrl url = stellarium::buildRunScriptUrl(host_, port_);
        const QByteArray body = stellarium::buildRunScriptBody(scriptDir_, cmd.payload);
        const QString context = QStringLiteral("scripts/run %1").arg(cmd.payload);
        emit logMessage(QStringLiteral("送信 POST %1 (%2)").arg(url.toString(), QString::fromUtf8(body)));
        postForm(url, body, context, true);
    } else {
        const QUrl url = stellarium::buildDirectScriptUrl(host_, port_);
        const QByteArray body = stellarium::buildDirectScriptBody(cmd.payload);
        const QString context = QStringLiteral("scripts/direct %1").arg(cmd.payload);
        emit logMessage(QStringLiteral("送信 POST %1 (%2)").arg(url.toString(), cmd.payload));
        postForm(url, body, context, true);
    }
}

void StellariumClient::postForm(const QUrl &url,
                                const QByteArray &body,
                                const QString &context,
                                bool continueCommandQueue)
{
    QNetworkRequest request(url);
    request.setTransferTimeout(kDefaultTimeoutMs);
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QStringLiteral("application/x-www-form-urlencoded; charset=utf-8"));

    QNetworkReply *reply = manager_.post(request, body);
    connect(reply, &QNetworkReply::finished, this, [this, reply, context, continueCommandQueue]() {
        const QString responseText = QString::fromUtf8(reply->readAll()).trimmed();
        const int httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const auto netErr = reply->error();
        const QString errStr = reply->errorString();
        reply->deleteLater();

        if (netErr != QNetworkReply::NoError) {
            const QString msg = QStringLiteral("失敗 %1 (HTTP %2): %3")
                                    .arg(context)
                                    .arg(httpStatus)
                                    .arg(errStr);
            emit logMessage(msg);
            emit requestFailed(context, msg);
            if (continueCommandQueue) {
                commandQueue_.clear();
                commandQueueInFlight_ = false;
            }
            return;
        }

        const QString summary = responseText.isEmpty() ? QStringLiteral("(空応答)") : responseText;
        emit logMessage(QStringLiteral("応答 %1 (HTTP %2): %3").arg(context).arg(httpStatus).arg(summary));
        emit scriptResponseReceived(context, responseText);

        if (continueCommandQueue) {
            sendNextQueuedCommand();
        }
    });
}

} // namespace isc
