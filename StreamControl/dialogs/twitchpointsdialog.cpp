#include "twitchpointsdialog.h"

#include <QDateTime>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPushButton>
#include <QSaveFile>
#include "../portablesettings.h"
#include <QShowEvent>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QVBoxLayout>

TwitchPointsDialog::TwitchPointsDialog(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("Twitch subscription points"));
    PortableSettings saved(QStringLiteral("StreamControlPlus"), QStringLiteral("TwitchPoints")); outputPath = saved.value("outputPath").toString();
    resize(520, 250);
    network = new QNetworkAccessManager(this);
    validationTimer = new QTimer(this);
    validationTimer->setInterval(50 * 60 * 1000);
    refreshTimer = new QTimer(this);
    refreshTimer->setInterval(60 * 1000);
    auto *layout = new QVBoxLayout(this);
    auto *instructions = new QLabel(tr("Enter a broadcaster user access token with channel:read:subscriptions. It is saved without encryption in streamcontrol-keys.json beside the application; never share it."), this);
    instructions->setWordWrap(true); layout->addWidget(instructions);
    tokenEdit = new QLineEdit(this);
    tokenEdit->setEchoMode(QLineEdit::Password);
    tokenEdit->setPlaceholderText(tr("Broadcaster user access token"));
    tokenEdit->setText(saved.value("token").toString());
    connect(tokenEdit, &QLineEdit::textEdited, this, [](const QString &value) { PortableSettings settings(QStringLiteral("StreamControlPlus"), QStringLiteral("TwitchPoints")); settings.setValue("token", value); });
    layout->addWidget(tokenEdit);
    auto *controls = new QHBoxLayout;
    connectButton = new QPushButton(tr("Connect"), this);
    disconnectButton = new QPushButton(tr("Disconnect"), this);
    refreshButton = new QPushButton(tr("Refresh now"), this);
    controls->addWidget(connectButton); controls->addWidget(disconnectButton); controls->addWidget(refreshButton);
    layout->addLayout(controls);
    pointsLabel = new QLabel(tr("Subscription points: unavailable"), this); layout->addWidget(pointsLabel);
    auto *outputButton = new QPushButton(tr("Choose output JSON…"), this); layout->addWidget(outputButton);
    outputLabel = new QLabel(outputPath.isEmpty() ? tr("No output file selected") : tr("Output: %1").arg(outputPath), this); outputLabel->setWordWrap(true); layout->addWidget(outputLabel);
    statusLabel = new QLabel(tr("Disconnected"), this); statusLabel->setWordWrap(true); layout->addWidget(statusLabel);
    connect(connectButton, &QPushButton::clicked, this, [this] { beginSession(); });
    connect(disconnectButton, &QPushButton::clicked, this, [this] { disconnectSession(tr("Disconnected")); });
    connect(refreshButton, &QPushButton::clicked, this, [this] { fetchPoints(); });
    connect(outputButton, &QPushButton::clicked, this, [this] { chooseOutput(); });
    connect(validationTimer, &QTimer::timeout, this, [this] { validateToken(false); });
    connect(refreshTimer, &QTimer::timeout, this, [this] { fetchPoints(); });
    updateControls();
}

QNetworkRequest TwitchPointsDialog::requestFor(const QUrl &url) const
{
    QNetworkRequest request(url);
    request.setTransferTimeout(15000);
    // Authentication headers are never forwarded to redirects.
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setRawHeader("Authorization", QByteArray("Bearer ") + token.toUtf8());
    return request;
}

void TwitchPointsDialog::showEvent(QShowEvent *event) {
    QDialog::showEvent(event);
    PortableSettings saved(QStringLiteral("StreamControlPlus"), QStringLiteral("TwitchPoints"));
    tokenEdit->setText(saved.value("token").toString());
}

void TwitchPointsDialog::beginSession()
{
    if (validating || connected) return;
    token = tokenEdit->text().trimmed();
    if (token.isEmpty() || token.contains('\r') || token.contains('\n')) {
        token.clear(); statusLabel->setText(tr("Enter a valid access token.")); return;
    }
    ++sessionGeneration;
    validateToken(true);
}

void TwitchPointsDialog::validateToken(bool initial)
{
    if (validating || token.isEmpty()) return;
    validating = true; updateControls();
    const int generation = sessionGeneration;
    QNetworkReply *reply = network->get(requestFor(QUrl(QStringLiteral("https://id.twitch.tv/oauth2/validate"))));
    connect(reply, &QNetworkReply::finished, this, [this, reply, generation, initial] {
        const int http = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray data = reply->readAll();
        const bool failed = reply->error() != QNetworkReply::NoError || http != 200;
        reply->deleteLater();
        if (generation != sessionGeneration) return;
        validating = false;
        const QJsonObject obj = QJsonDocument::fromJson(data).object();
        const QString id = obj.value("user_id").toString();
        const QString client = obj.value("client_id").toString();
        const QString user = obj.value("login").toString();
        bool hasScope = false;
        for (const QJsonValue &scope : obj.value("scopes").toArray())
            if (scope.toString() == QStringLiteral("channel:read:subscriptions")) hasScope = true;
        if (failed || id.isEmpty() || client.isEmpty() || user.isEmpty() || !hasScope || obj.value("expires_in").toInt() <= 0 || (!initial && (id != broadcasterId || client != clientId))) {
            disconnectSession(tr("Token validation failed or the required subscription scope is missing. Reconnect to try again.")); return;
        }
        broadcasterId = id; clientId = client; login = user; connected = true;
        statusLabel->setText(tr("Connected as %1").arg(login));
        validationTimer->start(); refreshTimer->start(); updateControls();
        if (initial) fetchPoints();
    });
}

void TwitchPointsDialog::fetchPoints()
{
    if (!connected || fetching || validating) return;
    fetching = true; updateControls();
    const int generation = sessionGeneration;
    QUrl url(QStringLiteral("https://api.twitch.tv/helix/subscriptions"));
    QUrlQuery query; query.addQueryItem(QStringLiteral("broadcaster_id"), broadcasterId);
    query.addQueryItem(QStringLiteral("first"), QStringLiteral("1")); url.setQuery(query);
    QNetworkRequest request = requestFor(url);
    request.setRawHeader("Client-Id", clientId.toUtf8());
    QNetworkReply *reply = network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, generation] {
        const int http = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray data = reply->readAll();
        const bool failed = reply->error() != QNetworkReply::NoError || http != 200;
        reply->deleteLater();
        if (generation != sessionGeneration) return;
        fetching = false; updateControls();
        if (http == 401) { disconnectSession(tr("Twitch rejected the token. Reconnect to continue.")); return; }
        if (failed) { statusLabel->setText(tr("Subscription refresh failed (HTTP %1). Existing output was retained.").arg(http)); return; }
        const QJsonObject obj = QJsonDocument::fromJson(data).object();
        if (!obj.value("points").isDouble() || !obj.value("total").isDouble() || obj.value("points").toInt(-1) < 0 || obj.value("total").toInt(-1) < 0) {
            statusLabel->setText(tr("Twitch returned an unexpected subscription response. Existing output was retained.")); return;
        }
        const int points = obj.value("points").toInt();
        const int total = obj.value("total").toInt();
        const QString updated = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
        pointsLabel->setText(tr("Subscription points: %1 (subscribers: %2)").arg(points).arg(total));
        if (!outputPath.isEmpty()) writeOutput(points, total, updated);
        else statusLabel->setText(tr("Connected as %1. Choose an output file to publish points.").arg(login));
    });
}

void TwitchPointsDialog::disconnectSession(const QString &message)
{
    ++sessionGeneration; connected = false; validating = false; fetching = false;
    validationTimer->stop(); refreshTimer->stop();
    for (QNetworkReply *reply : network->findChildren<QNetworkReply *>())
        if (reply->isRunning()) reply->abort();
    token.clear(); clientId.clear(); broadcasterId.clear(); login.clear();
    pointsLabel->setText(tr("Subscription points: unavailable")); statusLabel->setText(message);
    updateControls();
}

void TwitchPointsDialog::chooseOutput()
{
    QString path = QFileDialog::getSaveFileName(this, tr("Choose Twitch output file"), outputPath.isEmpty() ? QStringLiteral("twitch-points.json") : outputPath, tr("JSON files (*.json)"));
    if (path.isEmpty()) return;
    if (!path.endsWith(".json", Qt::CaseInsensitive)) path += ".json";
    const QString name = QFileInfo(path).fileName();
    if (name.compare("streamcontrol.json", Qt::CaseInsensitive) == 0 || name.compare("schedule.json", Qt::CaseInsensitive) == 0 || name.compare("broadcast-controls.json", Qt::CaseInsensitive) == 0) {
        statusLabel->setText(tr("Choose a separate output file.")); return;
    }
    outputPath = path; PortableSettings settings(QStringLiteral("StreamControlPlus"), QStringLiteral("TwitchPoints")); settings.setValue("outputPath", outputPath); outputLabel->setText(tr("Output: %1").arg(path));
    if (connected) fetchPoints();
}

void TwitchPointsDialog::writeOutput(int points, int subscriptions, const QString &updatedAt)
{
    QJsonObject result;
    result.insert("version", 1); result.insert("channel", login);
    result.insert("subscription_points", points); result.insert("subscriptions", subscriptions);
    result.insert("updated_at", updatedAt);
    QSaveFile file(outputPath);
    if (!file.open(QIODevice::WriteOnly)) { statusLabel->setText(tr("Output failed: %1").arg(file.errorString())); return; }
    const QByteArray bytes = QJsonDocument(result).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size()) { statusLabel->setText(tr("Output failed: %1").arg(file.errorString())); file.cancelWriting(); return; }
    if (!file.commit()) { statusLabel->setText(tr("Output failed: %1").arg(file.errorString())); return; }
    statusLabel->setText(tr("Points updated for %1.").arg(login));
}

void TwitchPointsDialog::updateControls()
{
    tokenEdit->setEnabled(!connected && !validating);
    connectButton->setEnabled(!connected && !validating);
    disconnectButton->setEnabled(connected || validating);
    refreshButton->setEnabled(connected && !validating && !fetching);
}
