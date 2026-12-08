#include "lockoutviewer.h"
#include "bingoteams.h"
#include <QSet>
#include <QFileDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QFormLayout>
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>
#include <QUuid>
#include <QtWebSockets/QWebSocket>
#include <QtWebSockets/QWebSocketServer>
#include <QHostAddress>
#include <QTimer>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include "viewerassets.h"
#include "../portablesettings.h"
#include <QVBoxLayout>

LockoutViewer::LockoutViewer(QWidget *parent) : QDialog(parent) {
    setWindowTitle(tr("Lockout.live Viewer"));
    resize(800, 760);
    auto *layout = new QVBoxLayout(this);
    socket = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
    localServer = new QWebSocketServer(QStringLiteral("Lockout board"), QWebSocketServer::NonSecureMode, this);
    browserKey = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const bool listening = localServer->listen(QHostAddress::LocalHost, 0);
    connect(localServer, &QWebSocketServer::newConnection, this, [this] {
        while (localServer->hasPendingConnections()) {
            QWebSocket *client = localServer->nextPendingConnection();
            if (!client) continue;
            if (QUrlQuery(client->requestUrl()).queryItemValue("key") != browserKey) { client->close(); client->deleteLater(); continue; }
            browserClients.append(client);
            connect(client, &QWebSocket::disconnected, this, [this, client] { browserClients.removeAll(client); client->deleteLater(); });
            if (!lastFrame.isEmpty()) client->sendTextMessage(lastFrame);
        }
    });
    if (!listening) QTimer::singleShot(0, this, [this] { status->setText(tr("Local board server could not start; OBS live updates are unavailable.")); });
    sessionId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    auto *form = new QFormLayout;
    serverEdit = new QLineEdit(QStringLiteral("us-east.lockout.live"), this);
    roomEdit = new QLineEdit(this); roomEdit->setPlaceholderText(tr("Room ID or invite link"));
    roomCodeEdit = new QLineEdit(this); roomCodeEdit->setEchoMode(QLineEdit::Password);
    nameEdit = new QLineEdit(QStringLiteral("StreamControl Plus"), this);
    form->addRow(tr("Spectator name:"), nameEdit);
    form->addRow(tr("Server host:"), serverEdit); form->addRow(tr("Room:"), roomEdit);
    form->addRow(tr("Room password:"), roomCodeEdit);
    PortableSettings saved(QStringLiteral("StreamControlPlus"), QStringLiteral("LockoutViewer"));
    serverEdit->setText(saved.value("server", serverEdit->text()).toString());
    roomEdit->setText(saved.value("room").toString());
    roomCodeEdit->setText(saved.value("roomCode").toString());
    nameEdit->setText(saved.value("name", nameEdit->text()).toString());
    outputPath = saved.value("outputPath").toString();
    const auto saveInput = [this] {
        PortableSettings settings(QStringLiteral("StreamControlPlus"), QStringLiteral("LockoutViewer"));
        settings.setValue("server", serverEdit->text()); settings.setValue("room", roomEdit->text());
        settings.setValue("roomCode", roomCodeEdit->text());
        settings.setValue("name", nameEdit->text());
    };
    for (QLineEdit *edit : {serverEdit, roomEdit, roomCodeEdit, nameEdit})
        connect(edit, &QLineEdit::textChanged, this, saveInput);
    layout->addLayout(form);
    auto *connectButton = new QPushButton(tr("Connect"), this);
    connect(connectButton, &QPushButton::clicked, this, [this] { connectRoom(); });
    connect(socket, &QWebSocket::textMessageReceived, this, [this](const QString &m) { socketMessage(m); });
    connect(socket, &QWebSocket::disconnected, this, [this] { status->setText(tr("Disconnected. Last output may be stale.")); if(teamScores) teamScores->updateScores(); });
    auto *help = new QLabel(tr("Connection settings, including the room code, are stored locally."), this);
    help->setWordWrap(true); layout->addWidget(help);
    auto *buttons = new QHBoxLayout;
    auto *disconnectButton = new QPushButton(tr("Disconnect"), this);
    auto *output = new QPushButton(tr("Choose HTML output…"), this);
    buttons->addWidget(connectButton, 1); buttons->addWidget(disconnectButton, 1); buttons->addWidget(output, 1); layout->addLayout(buttons);
    connect(disconnectButton, &QPushButton::clicked, this, [this] {
        socket->abort();
        status->setText(tr("Disconnected. The last board remains visible and may be stale."));
    });
    outputLabel = new QLabel(outputPath.isEmpty() ? tr("No HTML output selected") : tr("Output: %1").arg(outputPath), this); outputLabel->setWordWrap(true); layout->addWidget(outputLabel);
    status = new QLabel(tr("Waiting for a board snapshot."), this); status->setWordWrap(true); layout->addWidget(status);
    auto *colorGrid = new QGridLayout;
    const QMap<QString, QString> palette = {{"#af321e", "Red"}, {"#009b32", "Green"}, {"#004b9b", "Blue"}, {"#9b329b", "Magenta"}, {"#009b9b", "Teal"}, {"#cfaa1b", "Yellow"}, {"#c4760f", "Orange"}, {"#6200a3", "Purple"}};
    int colorIndex = 0;
    for (auto it = palette.cbegin(); it != palette.cend(); ++it, ++colorIndex) {
        const QString key = it.key(); auto *edit = new QLineEdit(saved.value("overrides/" + key.mid(1), key).toString(), this);
        edit->setMaxLength(7); colorEdits.insert(key, edit);
        colorGrid->addWidget(new QLabel(it.value(), this), (colorIndex / 4) * 2, colorIndex % 4);
        colorGrid->addWidget(edit, (colorIndex / 4) * 2 + 1, colorIndex % 4);
        connect(edit, &QLineEdit::editingFinished, this, [this, key, edit] { PortableSettings settings(QStringLiteral("StreamControlPlus"), QStringLiteral("LockoutViewer")); settings.setValue("overrides/" + key.mid(1), edit->text()); render(); });
    }
    auto *grid = new QGridLayout; layout->addLayout(grid, 1);
    for (int i = 0; i < 25; ++i) { auto *label = new QLabel(this); label->setAlignment(Qt::AlignCenter); label->setWordWrap(true); label->setMinimumSize(80,55); label->setStyleSheet("border: 1px solid #aaa; background: #333; color: white;"); squares.append(label); grid->addWidget(label,i / 5,i % 5); }
    layout->addLayout(colorGrid);
    teamScores = new BingoTeams("lockout", {{"Red","#af321e"},{"Green","#009b32"},{"Blue","#004b9b"},{"Magenta","#9b329b"},{"Teal","#009b9b"},{"Yellow","#cfaa1b"},{"Orange","#c4760f"},{"Purple","#6200a3"}}, [this] {
        BingoTeams::Counts result; for (const auto &entry : claims) { QSet<QString> seen; for (const auto &v : entry.toArray()) { const QString c=v.isObject()?v.toObject().value("color").toString():v.toString(); if(c.size()>=7)seen.insert(c.left(7).toLower()); } for(const auto &c:seen)++result[c]; } return result;
    }, [this] { return claims.size()==25 && socket->state()==QAbstractSocket::ConnectedState; }, this); layout->addWidget(teamScores);
    auto *resetColors = new QPushButton(tr("Reset colors to defaults"), this); layout->addWidget(resetColors);
    connect(resetColors, &QPushButton::clicked, this, [this, palette] {
        PortableSettings settings(QStringLiteral("StreamControlPlus"), QStringLiteral("LockoutViewer"));
        for (auto it=palette.cbegin(); it!=palette.cend(); ++it) { colorEdits.value(it.key())->setText(it.key()); settings.setValue("overrides/" + it.key().mid(1), it.key()); }
        render();
    });

    connect(output, &QPushButton::clicked, this, [this] { chooseOutput(); });
}

void LockoutViewer::connectRoom() {
    PortableSettings savedToken(QStringLiteral("StreamControlPlus"), QStringLiteral("LockoutViewer"));
    const QString socketToken = savedToken.value("token").toString();
    const QString host = serverEdit->text().trimmed().toLower();
    QString room = roomEdit->text().trimmed();
    if (room.startsWith("https://")) { QUrl link(room); if (link.host() != "lockout.live") { status->setText(tr("Enter a Lockout.live invite URL.")); return; } QUrlQuery query(link); room = query.queryItemValue("id"); }
    if (!QRegularExpression("^[a-z0-9-]+\\.lockout\\.live$").match(host).hasMatch() || !QRegularExpression("^[A-Za-z0-9-]{1,150}$").match(room).hasMatch() || socketToken.trimmed().isEmpty()) { status->setText(tr("Enter a valid server and room; set the socket token in Widget Settings → Lockout.live.")); return; }
    joinName = nameEdit->text().trimmed(); joinColor = QStringLiteral("#6200a3e6");
    if (joinName.isEmpty()) { status->setText(tr("Enter a spectator name.")); return; }
    socket->abort(); objectives = QJsonArray(); claims = QJsonArray(); for (auto *cell : squares) cell->clear(); if(teamScores) teamScores->updateScores();
    QNetworkRequest request(QUrl(QStringLiteral("wss://%1/socket.io/?EIO=4&transport=websocket").arg(host)));
    request.setRawHeader("Origin", "https://lockout.live");
    request.setRawHeader("room-id", room.toUtf8());
    if (!roomCodeEdit->text().isEmpty()) request.setRawHeader("room-code", roomCodeEdit->text().toUtf8());
    status->setText(tr("Connecting; waiting for a board snapshot…")); socket->open(request);
}

void LockoutViewer::socketMessage(const QString &message) {
    if (message.startsWith('0')) {
        PortableSettings savedToken(QStringLiteral("StreamControlPlus"), QStringLiteral("LockoutViewer"));
        QJsonObject auth; auth.insert("token", savedToken.value("token").toString()); auth.insert("clientSessionId", sessionId);
        socket->sendTextMessage(QStringLiteral("40") + QString::fromUtf8(QJsonDocument(auth).toJson(QJsonDocument::Compact))); return;
    }
    if (message == "2") { socket->sendTextMessage("3"); return; }
    if (message.startsWith("44")) { status->setText(tr("Socket authentication rejected. Check the token and room settings.")); return; }
    if (message.startsWith("40")) {
        QJsonObject player; player.insert("name", joinName); player.insert("color", joinColor);
        QJsonArray event; event.append(QStringLiteral("user-joined")); event.append(player);
        socket->sendTextMessage(QStringLiteral("42") + QString::fromUtf8(QJsonDocument(event).toJson(QJsonDocument::Compact)));
        status->setText(tr("Joined as %1; waiting for another room client to send the board.").arg(joinName)); return;
    }
    if (message.startsWith("42")) {
        const QJsonDocument d = QJsonDocument::fromJson(message.mid(2).toUtf8());
        if (!d.isArray() || d.array().isEmpty()) return;
        const QString name = d.array().at(0).toString();
        if (name == "new-user-game-status" || name == "game-cell-colors-update") { applyMessage(message); }
    }
}

void LockoutViewer::applyMessage(const QString &messageText) {
    QString text = messageText.trimmed();
    if (text.startsWith("42")) text.remove(0, 2);
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(text.toUtf8(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isArray() || doc.array().size() < 2 || !doc.array().at(0).isString() || !doc.array().at(1).isObject()) { status->setText(tr("Expected a Socket.IO event array. Existing board retained.")); return; }
    const QJsonArray message = doc.array(); const QString event = message.at(0).toString(); const QJsonObject data = message.at(1).toObject();
    if (event == "new-user-game-status") {
        const QJsonArray candidate = data.value("boardObjectives").toArray();
        const QJsonArray completed = data.value("completedObjectives").toArray();
        if (candidate.size() != 25 || completed.size() != 25) { status->setText(tr("Snapshot must have 25 objectives and 25 claim lists. Existing board retained.")); return; }
        for (int i = 0; i < 25; ++i) {
            if (!candidate.at(i).isObject() || !candidate.at(i).toObject().value("goal").isString() || !completed.at(i).isArray()) { status->setText(tr("Unexpected snapshot format. Existing board retained.")); return; }
        }
        objectives = candidate; claims = completed; render(); return;
    }
    if (event == "game-cell-colors-update") {
        if (objectives.size() != 25) { status->setText(tr("Apply a snapshot first.")); return; }
        const QJsonValue idx = data.value("index");
        if (!idx.isDouble() || idx.toDouble() != idx.toInt(-1) || idx.toInt(-1) < 0 || idx.toInt(-1) >= 25 || !data.value("colors").isArray()) { status->setText(tr("Invalid square update. Existing board retained.")); return; }
        claims[idx.toInt()] = data.value("colors").toArray(); render(); return;
    }
    status->setText(tr("Unsupported event: %1. Existing board retained.").arg(event));
}

void LockoutViewer::chooseOutput() {
    QString path = QFileDialog::getSaveFileName(this, tr("Choose Lockout HTML output"), outputPath.isEmpty() ? QStringLiteral("lockout-board.html") : outputPath, tr("HTML files (*.html)"));
    if (path.isEmpty()) return;
    if (!path.endsWith(".html", Qt::CaseInsensitive)) path += ".html";
    outputPath = path; PortableSettings settings(QStringLiteral("StreamControlPlus"), QStringLiteral("LockoutViewer")); settings.setValue("outputPath", outputPath); outputLabel->setText(tr("Output: %1").arg(path)); render();
}

void LockoutViewer::render() {
    if (teamScores) teamScores->updateScores();
    if (objectives.size() != 25 || claims.size() != 25) return;
    QJsonArray displayCells;
    QString html=ViewerAssets::htmlStart(QStringLiteral("lockout"),localServer->serverPort(),browserKey);
    const QRegularExpression validColor("^#[0-9a-fA-F]{6}([0-9a-fA-F]{2})?$");
    for (int i = 0; i < 25; ++i) {
        const QJsonObject goal = objectives.at(i).toObject(); QString title = goal.value("goal").toString();
        // Some deployments may send the unresolved template with a selected amount.
        if (title.contains("{{X}}") && goal.value("amount").isDouble()) title.replace("{{X}}", QString::number(goal.value("amount").toDouble()));
        QStringList colors;
        for (const QJsonValue &v : claims.at(i).toArray()) {
            QString c = v.isObject() ? v.toObject().value("color").toString() : v.toString();
            if (validColor.match(c).hasMatch()) {
                const QString source = c.left(7).toLower();
                if (colorEdits.contains(source)) {
                    const QString replacement = colorEdits.value(source)->text().trimmed();
                    if (!QRegularExpression("^#[0-9a-fA-F]{6}$").match(replacement).hasMatch()) { status->setText(tr("Invalid hex color override for %1.").arg(source)); return; }
                    c = replacement + (c.size() == 9 ? c.mid(7) : QString());
                }
                colors.append(c);
            }
        }
        QString background = colors.isEmpty() ? QString() : colors.size() == 1 ? colors.first() : "linear-gradient(135deg," + colors.join(',') + ")";
        squares.at(i)->setText(title); squares.at(i)->setStyleSheet("border:1px solid #aaa;color:white;background:" + (colors.isEmpty() ? "#333333" : colors.first().left(7)) + ";");
        QJsonObject displayed; displayed.insert("name", title); displayed.insert("background", background); displayCells.append(displayed);
        html += "<div class=\"cell\" style=\"background:" + background + "\">" + title.toHtmlEscaped() + "</div>";
    }
    lastFrame = QString::fromUtf8(QJsonDocument(displayCells).toJson(QJsonDocument::Compact));
    for (QWebSocket *client : browserClients)
        if (client->state() == QAbstractSocket::ConnectedState) client->sendTextMessage(lastFrame);
    html += ViewerAssets::htmlEnd(QStringLiteral("lockout"));
    if (!localServer->isListening()) { status->setText(tr("Local board server unavailable; OBS live updates are disabled.")); return; }
    if (outputPath.isEmpty()) { status->setText(tr("Board loaded. Choose an HTML output to publish.")); return; }
    QString assetError;
    if(!ViewerAssets::ensure(outputPath,QStringLiteral("lockout"),&assetError)){status->setText(tr("Cannot prepare board assets: %1").arg(assetError));return;}
    QSaveFile file(outputPath); if (!file.open(QIODevice::WriteOnly)) { status->setText(tr("Unable to write output: %1").arg(file.errorString())); return; }
    const QByteArray bytes = html.toUtf8();
    if (file.write(bytes) != bytes.size()) { file.cancelWriting(); status->setText(tr("Unable to write output.")); return; }
    if (!file.commit()) { status->setText(tr("Unable to save output: %1").arg(file.errorString())); return; }
    status->setText(tr("Board updated."));
}
