#include "bingodialog.h"
#include "bingoteams.h"
#include <QSet>
#include <QDateTime>
#include <QHostAddress>
#include <QUrlQuery>
#include <QUuid>
#include <QtWebSockets/QWebSocket>
#include <QtWebSockets/QWebSocketServer>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include "viewerassets.h"
#include "../portablesettings.h"
#include <QSet>
#include <QVector>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

BingoDialog::BingoDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(tr("BingoSync Viewer")); resize(760, 760);
    network = new QNetworkAccessManager(this);
    timer = new QTimer(this); timer->setInterval(30000);
    upstream = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
    reconnectTimer = new QTimer(this); reconnectTimer->setSingleShot(true); reconnectTimer->setInterval(3000);
    localServer = new QWebSocketServer(QStringLiteral("Bingo board"), QWebSocketServer::NonSecureMode, this);
    browserKey = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const bool listening = localServer->listen(QHostAddress::LocalHost, 0);
    connect(localServer, &QWebSocketServer::newConnection, this, [this] {
        while (localServer->hasPendingConnections()) {
            QWebSocket *client = localServer->nextPendingConnection();
            if (!client || QUrlQuery(client->requestUrl()).queryItemValue("key") != browserKey) { if (client) { client->close(); client->deleteLater(); } continue; }
            clients.append(client);
            connect(client, &QWebSocket::disconnected, this, [this, client] { clients.removeAll(client); client->deleteLater(); });
            if (!lastFrame.isEmpty()) client->sendTextMessage(lastFrame);
        }
    });
    connect(upstream, &QWebSocket::connected, this, [this] { QJsonObject auth; auth.insert("socket_key", socketKey); upstream->sendTextMessage(QString::fromUtf8(QJsonDocument(auth).toJson(QJsonDocument::Compact))); refresh(); });
    connect(upstream, &QWebSocket::textMessageReceived, this, [this](const QString &text) {
        QJsonObject message = QJsonDocument::fromJson(text.toUtf8()).object();
        if (message.value("type").toString() == "error") { connected = false; scoreBoardFresh = false; reconnectTimer->stop(); upstream->abort(); if(teamScores) teamScores->updateScores(); status->setText(tr("BingoSync socket authentication failed. Rejoin the room.")); return; }
        if (message.value("type").toString() == "goal") { if (pending) refreshAgain = true; else refresh(); }
    });
    connect(upstream, &QWebSocket::disconnected, this, [this] { scoreBoardFresh = false; if (connected && !socketKey.isEmpty()) { status->setText(tr("BingoSync disconnected; reconnecting. Board may be stale.")); if(teamScores) teamScores->updateScores(); reconnectTimer->start(); } });
    connect(reconnectTimer, &QTimer::timeout, this, [this] { openSocket(); });
    if (!listening) QTimer::singleShot(0, this, [this] { status->setText(tr("Local board server could not start.")); });
    auto *layout = new QVBoxLayout(this);
    auto *form = new QFormLayout;
    roomEdit = new QLineEdit(this); roomEdit->setPlaceholderText(tr("Room code or https://bingosync.com/room/..."));
    nameEdit = new QLineEdit(QStringLiteral("StreamControl Plus"), this);
    passwordEdit = new QLineEdit(this); passwordEdit->setEchoMode(QLineEdit::Password);
    PortableSettings saved(QStringLiteral("StreamControlPlus"), QStringLiteral("BingoSyncViewer"));
    roomEdit->setText(saved.value("room").toString());
    nameEdit->setText(saved.value("name", nameEdit->text()).toString());
    passwordEdit->setText(saved.value("password").toString());
    outputPath = saved.value("outputPath").toString();
    const auto saveSettings = [this] {
        PortableSettings settings(QStringLiteral("StreamControlPlus"), QStringLiteral("BingoSyncViewer"));
        settings.setValue("room", roomEdit->text()); settings.setValue("name", nameEdit->text());
        settings.setValue("password", passwordEdit->text());
    };
    for (QLineEdit *edit : {roomEdit, nameEdit, passwordEdit}) connect(edit, &QLineEdit::textChanged, this, saveSettings);
    form->addRow(tr("Room:"), roomEdit); form->addRow(tr("Spectator name:"), nameEdit); form->addRow(tr("Room password:"), passwordEdit);
    layout->addLayout(form);
    auto *buttons = new QHBoxLayout;
    auto *joinButton = new QPushButton(tr("Join as spectator"), this);
    auto *disconnectButton = new QPushButton(tr("Disconnect"), this);
    auto *outputButton = new QPushButton(tr("Choose HTML output…"), this);
    buttons->addWidget(joinButton); buttons->addWidget(disconnectButton); buttons->addWidget(outputButton); layout->addLayout(buttons);
    outputLabel = new QLabel(outputPath.isEmpty() ? tr("No HTML output selected") : tr("HTML output: %1").arg(outputPath), this); outputLabel->setWordWrap(true); layout->addWidget(outputLabel);
    status = new QLabel(tr("Disconnected"), this); status->setWordWrap(true); layout->addWidget(status);
    auto *grid = new QGridLayout; grid->setSpacing(2); layout->addLayout(grid, 1);
    for (int i = 0; i < 25; ++i) { auto *cell = new QLabel(this); cell->setWordWrap(true); cell->setAlignment(Qt::AlignCenter); cell->setMinimumSize(90, 60); cell->setStyleSheet("border: 1px solid #888; background: #333; color: white;"); cells.append(cell); grid->addWidget(cell, i / 5, i % 5); }
    auto *colors = new QGridLayout;
    const QMap<QString, QString> defaults = {{"red","#d84c4c"},{"blue","#397fcd"},{"green","#43995c"},{"orange","#e28a30"},{"purple","#9253b4"},{"navy","#334d8a"},{"teal","#278c8c"},{"brown","#885d43"},{"pink","#db78a5"},{"yellow","#d0b637"}};
    int n = 0;
    for (auto it = defaults.cbegin(); it != defaults.cend(); ++it, ++n) { auto *edit = new QLineEdit(saved.value("colors/" + it.key(), it.value()).toString(), this); edit->setMaxLength(7); colorEdits.insert(it.key(), edit); QString label = it.key(); if (!label.isEmpty()) label[0] = label[0].toUpper(); colors->addWidget(new QLabel(label, this), n / 5 * 2, n % 5); colors->addWidget(edit, n / 5 * 2 + 1, n % 5); connect(edit, &QLineEdit::editingFinished, this, [this, edit, colorName = it.key()] { PortableSettings settings(QStringLiteral("StreamControlPlus"), QStringLiteral("BingoSyncViewer")); settings.setValue("colors/" + colorName, edit->text()); publish(); }); }
    layout->addLayout(colors);
    teamScores = new BingoTeams("bingosync", {{"Red","red"},{"Blue","blue"},{"Green","green"},{"Orange","orange"},{"Purple","purple"},{"Navy","navy"},{"Teal","teal"},{"Brown","brown"},{"Pink","pink"},{"Yellow","yellow"}}, [this] {
        BingoTeams::Counts result; for (const auto &entry : board) { QSet<QString> seen; const QStringList values=entry.toObject().value("colors").toString().split(' ',Qt::SkipEmptyParts); for (const QString &value : values) seen.insert(value.toLower()); for (const auto &value : seen) ++result[value]; } return result;
    }, [this] { return connected && scoreBoardFresh && board.size()==25 && upstream->state()==QAbstractSocket::ConnectedState; }, this); layout->addWidget(teamScores);
    auto *resetColors = new QPushButton(tr("Reset colors to defaults"), this); layout->addWidget(resetColors);
    connect(resetColors, &QPushButton::clicked, this, [this, defaults] {
        PortableSettings settings(QStringLiteral("StreamControlPlus"), QStringLiteral("BingoSyncViewer"));
        for (auto it=defaults.cbegin(); it!=defaults.cend(); ++it) { colorEdits.value(it.key())->setText(it.value()); settings.setValue("colors/" + it.key(), it.value()); }
        publish();
    });

    connect(joinButton, &QPushButton::clicked, this, [this] { join(); });
    connect(disconnectButton, &QPushButton::clicked, this, [this] { disconnectRoom(); });
    connect(outputButton, &QPushButton::clicked, this, [this] { chooseOutput(); });
    connect(timer, &QTimer::timeout, this, [this] { refresh(); });
}

void BingoDialog::join() {
    disconnectRoom();
    QString value = roomEdit->text().trimmed();
    if (value.startsWith("http", Qt::CaseInsensitive)) {
        QUrl url(value); if (url.scheme() != "https" || url.host().compare("bingosync.com", Qt::CaseInsensitive) != 0) { status->setText(tr("Use a bingosync.com room URL.")); return; }
        const QStringList parts = url.path().split('/', Qt::SkipEmptyParts);
        if (parts.size() != 2 || parts[0] != "room") { status->setText(tr("Invalid BingoSync room URL.")); return; }
        value = parts[1];
    }
    if (!QRegularExpression("^[A-Za-z0-9_-]{1,100}$").match(value).hasMatch() || nameEdit->text().trimmed().isEmpty()) { status->setText(tr("Enter a valid room code and spectator name.")); return; }
    room = value; pending = true; const int session = generation;
    QNetworkRequest request(QUrl("https://bingosync.com/api/join-room"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setTransferTimeout(15000);
    QJsonObject data; data.insert("room", room); data.insert("nickname", nameEdit->text().trimmed()); data.insert("password", passwordEdit->text()); data.insert("is_spectator", true);
    status->setText(tr("Joining room…"));
    auto *reply = network->post(request, QJsonDocument(data).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply, session] {
        int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray response = reply->readAll();
        const QUrl redirect = reply->attribute(QNetworkRequest::RedirectionTargetAttribute).toUrl();
        reply->deleteLater(); if (session != generation) return;
        pending = false;
        // BingoSync may respond with a redirect after a successful join. The board request verifies access.
        if (code != 200 && code != 302 && code != 303) { status->setText(tr("Join failed (HTTP %1). Check the room code and password.").arg(code)); return; }
        connected = true; status->setText(tr("Checking board…")); refresh();
        if (code == 200) { socketKey = QJsonDocument::fromJson(response).object().value("socket_key").toString(); if (!socketKey.isEmpty()) openSocket(); else status->setText(tr("No BingoSync socket key; rejoin to retry.")); }
        else { QUrl target = QUrl(QStringLiteral("https://bingosync.com")).resolved(redirect); if (target.scheme() != "https" || target.host() != "bingosync.com") { status->setText(tr("Unexpected join redirect; socket unavailable.")); return; } getSocketKey(target, session); }
    });
}

void BingoDialog::disconnectRoom() {
    ++generation; connected = false; scoreBoardFresh = false; pending = false; refreshAgain = false; timer->stop(); reconnectTimer->stop(); upstream->abort(); socketKey.clear(); lastFrame.clear(); publishClients();
    for (auto *reply : network->findChildren<QNetworkReply *>()) if (reply->isRunning()) reply->abort();
    room.clear(); board = QJsonArray(); for (auto *cell : cells) cell->clear(); if (teamScores) teamScores->updateScores();
    status->setText(tr("Disconnected. The last published HTML remains on disk."));
}

void BingoDialog::refresh() {
    if (!connected || pending) return;
    pending = true; const int session = generation;
    QNetworkRequest request(QUrl(QStringLiteral("https://bingosync.com/room/%1/board").arg(room)));
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy); request.setTransferTimeout(15000);
    auto *reply = network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, session] {
        int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool failed = reply->error() != QNetworkReply::NoError || code != 200;
        QJsonParseError error; QJsonDocument doc = QJsonDocument::fromJson(reply->readAll(), &error);
        reply->deleteLater(); if (session != generation) return; pending = false;
        if (refreshAgain) { refreshAgain = false; refresh(); return; }
        if (failed || error.error != QJsonParseError::NoError || !doc.isArray() || doc.array().size() != 25) { status->setText(tr("Could not read a 5×5 board (HTTP %1). Retrying; last output retained.").arg(code)); timer->start(); return; }
        QJsonArray ordered; QVector<QJsonObject> items(25); QSet<int> seen;
        for (const auto &entry : doc.array()) { QJsonObject item = entry.toObject(); QRegularExpressionMatch match = QRegularExpression("^slot([1-9]|1[0-9]|2[0-5])$").match(item.value("slot").toString());
            if (!entry.isObject() || !match.hasMatch() || !item.value("name").isString() || !item.value("colors").isString()) { status->setText(tr("Unexpected board data; last output retained.")); timer->start(); return; }
            int index = match.captured(1).toInt() - 1; if (seen.contains(index)) { status->setText(tr("Duplicate board slot; last output retained.")); timer->start(); return; } seen.insert(index); items[index] = item;
        }
        for (const auto &item : items) ordered.append(item); board = ordered; scoreBoardFresh = upstream->state()==QAbstractSocket::ConnectedState; publish(); timer->start();
    });
}

void BingoDialog::chooseOutput() {
    QString path = QFileDialog::getSaveFileName(this, tr("Save bingo board HTML"), outputPath.isEmpty() ? QStringLiteral("bingo-board.html") : outputPath, tr("HTML files (*.html)"));
    if (path.isEmpty()) return; if (!path.endsWith(".html", Qt::CaseInsensitive)) path += ".html";
    outputPath = path; PortableSettings settings(QStringLiteral("StreamControlPlus"), QStringLiteral("BingoSyncViewer")); settings.setValue("outputPath", outputPath); outputLabel->setText(tr("HTML output: %1").arg(path)); publish();
}

void BingoDialog::publish() {
    if (teamScores) teamScores->updateScores();
    if (board.size() != 25) return;
    QMap<QString, QString> colors;
    for (auto it = colorEdits.cbegin(); it != colorEdits.cend(); ++it) {
        QString value = it.value()->text().trimmed();
        if (!QRegularExpression("^#[a-fA-F0-9]{6}$").match(value).hasMatch()) { status->setText(tr("Invalid hex color for %1; use #RRGGBB. Last output retained.").arg(it.key())); return; }
        colors.insert(it.key(), value);
    }
    QJsonArray displayCells;
    QString html=ViewerAssets::htmlStart(QStringLiteral("bingosync"),localServer->serverPort(),browserKey);
    for (int i = 0; i < 25; ++i) {
        QJsonObject cell = board[i].toObject(); QString name = cell.value("name").toString(); QStringList used;
        for (const auto &color : cell.value("colors").toString().split(' ', Qt::SkipEmptyParts)) { QString key = color.toLower(); if (colors.contains(key) && !used.contains(colors.value(key))) used.append(colors.value(key)); }
        QString background = used.isEmpty() ? QString() : used.size() == 1 ? used.first() : "linear-gradient(135deg," + used.join(',') + ")";
        cells[i]->setText(name); cells[i]->setStyleSheet("border:1px solid #aaa; color:white; background:" + (used.isEmpty() ? "#333333" : used.first()) + ";");
        QJsonObject out; out.insert("name", name); out.insert("background", background); displayCells.append(out);
        html += "<div class=\"cell\" style=\"background:" + background + "\">" + name.toHtmlEscaped() + "</div>";
    }
    lastFrame = QString::fromUtf8(QJsonDocument(displayCells).toJson(QJsonDocument::Compact));
    publishClients();
    html += ViewerAssets::htmlEnd(QStringLiteral("bingosync"));
    if (!localServer->isListening()) { status->setText(tr("Local board server unavailable; OBS updates are disabled.")); return; }
    if (outputPath.isEmpty()) { status->setText(tr("Board updated. Choose an HTML output to publish.")); return; }
    QString assetError;
    if(!ViewerAssets::ensure(outputPath,QStringLiteral("bingosync"),&assetError)){status->setText(tr("Cannot prepare board assets: %1").arg(assetError));return;}
    QSaveFile file(outputPath); if (!file.open(QIODevice::WriteOnly)) { status->setText(tr("Cannot write HTML: %1").arg(file.errorString())); return; }
    QByteArray bytes = html.toUtf8(); if (file.write(bytes) != bytes.size() || !file.commit()) { status->setText(tr("Could not save HTML output.")); return; }
    status->setText(tr("Board updated at %1.").arg(QDateTime::currentDateTime().toString("HH:mm:ss")));
}

void BingoDialog::publishClients() { for (QWebSocket *client : clients) if (client->state() == QAbstractSocket::ConnectedState) client->sendTextMessage(lastFrame); }
void BingoDialog::openSocket() { if (connected && !socketKey.isEmpty()) upstream->open(QUrl(QStringLiteral("wss://sockets.bingosync.com/broadcast"))); }
void BingoDialog::getSocketKey(const QUrl &url, int session) {
    QNetworkRequest request(url); request.setTransferTimeout(15000); request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    QNetworkReply *reply = network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, session] {
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt(); const QJsonObject data = QJsonDocument::fromJson(reply->readAll()).object(); reply->deleteLater();
        if (session != generation) return;
        socketKey = data.value("socket_key").toString();
        if (code != 200 || socketKey.isEmpty()) { status->setText(tr("Could not obtain a BingoSync socket key. Rejoin to retry.")); return; }
        openSocket();
    });
}
