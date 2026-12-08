#include "kevcygviewer.h"
#include "bingoteams.h"
#include <QAbstractSocket>
#include <QDateTime>
#include <QFileDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkRequest>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include "viewerassets.h"
#include "../portablesettings.h"
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QUuid>
#include <QVBoxLayout>
#include <QtWebSockets/QWebSocket>
#include <QtWebSockets/QWebSocketServer>

namespace {
const QMap<QString, QString> kevcygDefaults = {
    {"Ruby", "#DB1111"}, {"Sapphire", "#195BD7"}, {"Emerald", "#159C0E"},
    {"Pink", "#FF69B4"}, {"Purple", "#8013E0"}
};
}

KevcygViewer::KevcygViewer(QWidget *parent) : QDialog(parent) {
    setWindowTitle(tr("Kevcyg Bingo Viewer")); resize(780, 800);
    PortableSettings saved("StreamControlPlus", "KevcygViewer");
    upstream = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
    reconnect = new QTimer(this); reconnect->setSingleShot(true); reconnect->setInterval(3000);
    server = new QWebSocketServer(QStringLiteral("Kevcyg board"), QWebSocketServer::NonSecureMode, this);
    browserKey = QUuid::createUuid().toString(QUuid::WithoutBraces);
    server->listen(QHostAddress::LocalHost, 0);
    connect(server, &QWebSocketServer::newConnection, this, [this] {
        while (server->hasPendingConnections()) {
            QWebSocket *c = server->nextPendingConnection();
            if (!c) continue;
            if (QUrlQuery(c->requestUrl()).queryItemValue("key") != browserKey) { c->close(); c->deleteLater(); continue; }
            clients.append(c);
            connect(c, &QWebSocket::disconnected, this, [this, c] { clients.removeAll(c); c->deleteLater(); });
            if (!lastFrame.isEmpty()) c->sendTextMessage(lastFrame);
        }
    });
    auto *layout = new QVBoxLayout(this); auto *form = new QFormLayout;
    urlEdit = new QLineEdit(saved.value("url").toString(), this); urlEdit->setPlaceholderText("https://bingo.kevcyg.net/board?host=wss://chat.kevcyg.net");
    nameEdit = new QLineEdit(saved.value("name", "StreamControl Plus").toString(), this);
    form->addRow(tr("Board link:"), urlEdit); form->addRow(tr("Spectator name:"), nameEdit); layout->addLayout(form);
    auto *row = new QHBoxLayout; auto *joinButton = new QPushButton(tr("Join as spectator"), this); auto *disconnectButton = new QPushButton(tr("Disconnect"), this); auto *choose = new QPushButton(tr("Choose HTML output…"), this);
    row->addWidget(joinButton); row->addWidget(disconnectButton); row->addWidget(choose); layout->addLayout(row);
    outputPath = saved.value("outputPath").toString(); outputLabel = new QLabel(outputPath.isEmpty() ? tr("No HTML output selected") : tr("HTML output: %1").arg(outputPath), this); outputLabel->setWordWrap(true); layout->addWidget(outputLabel);
    status = new QLabel(server->isListening() ? tr("Disconnected") : tr("Local board server unavailable; OBS updates disabled."), this); status->setWordWrap(true); layout->addWidget(status);
    auto *grid = new QGridLayout; grid->setSpacing(2); layout->addLayout(grid, 1);
    for (int i=0; i<25; ++i) { auto *cell = new QLabel(this); cell->setAlignment(Qt::AlignCenter); cell->setWordWrap(true); cell->setMinimumSize(90,60); cell->setStyleSheet("border:1px solid #888; background:#101010; color:white;"); cells.append(cell); grid->addWidget(cell,i/5,i%5); }
    auto *colors = new QGridLayout;
    const QStringList teams = {"Ruby", "Sapphire", "Emerald", "Pink", "Purple"};
    for (int i=0; i<teams.size(); ++i) {
        const QString team=teams.at(i);
        QString value=saved.value("override/"+team).toString();
        if (value.isEmpty()) value=kevcygDefaults.value(team);
        auto *edit=new QLineEdit(value,this); edit->setMaxLength(7); overrides.insert(team,edit);
        colors->addWidget(new QLabel(team,this),0,i); colors->addWidget(edit,1,i);
        connect(edit,&QLineEdit::editingFinished,this,[this]{saveSettings();publish();});
    }
    layout->addLayout(colors);
    teamScores = new BingoTeams("kevcyg", {{"Ruby","#db1111"},{"Sapphire","#195bd7"},{"Emerald","#159c0e"},{"Pink","#ff69b4"},{"Purple","#8013e0"}}, [this] {
        BingoTeams::Counts result; for(const auto &v:board) ++result[v.toObject().value("color").toString().toLower()]; return result;
    }, [this] { return scoreBoardFresh && board.size()==25 && upstream->state()==QAbstractSocket::ConnectedState; }, this); layout->addWidget(teamScores);
    auto *resetColors = new QPushButton(tr("Reset colors to defaults"),this); layout->addWidget(resetColors);
    connect(resetColors,&QPushButton::clicked,this,[this] {
        for(auto it=kevcygDefaults.cbegin();it!=kevcygDefaults.cend();++it) overrides.value(it.key())->setText(it.value());
        saveSettings(); publish();
    });

    connect(urlEdit,&QLineEdit::textChanged,this,[this]{saveSettings();}); connect(nameEdit,&QLineEdit::textChanged,this,[this]{saveSettings();});
    connect(joinButton,&QPushButton::clicked,this,[this]{wanted=true;join();});
    connect(disconnectButton,&QPushButton::clicked,this,[this]{wanted=false;scoreBoardFresh=false;reconnect->stop();upstream->abort();if(teamScores)teamScores->updateScores();status->setText(tr("Disconnected. Last board may be stale."));});
    connect(choose,&QPushButton::clicked,this,[this]{QString path=QFileDialog::getSaveFileName(this,tr("Save board HTML"),outputPath.isEmpty()?QStringLiteral("kevcyg-board.html"):outputPath,tr("HTML files (*.html)"));if(path.isEmpty())return;if(!path.endsWith(".html",Qt::CaseInsensitive))path+=".html";outputPath=path;saveSettings();outputLabel->setText(tr("HTML output: %1").arg(path));publish();});
    connect(upstream,&QWebSocket::connected,this,[this]{QJsonObject hello; hello.insert("username",nameEdit->text().trimmed()); upstream->sendTextMessage(QString::fromUtf8(QJsonDocument(hello).toJson(QJsonDocument::Compact)));status->setText(tr("Connected; waiting for board…"));});
    connect(upstream,&QWebSocket::textMessageReceived,this,[this](const QString &message){QJsonParseError e;const QJsonDocument doc=QJsonDocument::fromJson(message.toUtf8(),&e);if(e.error!=QJsonParseError::NoError||!doc.isObject())return;const QJsonObject o=doc.object();if(o.value("type").toString()!="board")return;const QJsonArray a=o.value("data").toArray();if(a.size()!=25){status->setText(tr("Expected a 5×5 board; last board retained."));return;}const QRegularExpression hex("^#[0-9a-fA-F]{6}$");for(const auto &v:a){if(!v.isObject()||!v.toObject().value("name").isString()||!hex.match(v.toObject().value("color").toString()).hasMatch()){status->setText(tr("Unexpected board format; last board retained."));return;}}board=a;scoreBoardFresh=true;publish();});
    connect(upstream,&QWebSocket::disconnected,this,[this]{scoreBoardFresh=false;if(teamScores)teamScores->updateScores();if(wanted){status->setText(tr("Disconnected; reconnecting. Last board may be stale."));reconnect->start();}});
    connect(reconnect,&QTimer::timeout,this,[this]{if(wanted)join();});
}
void KevcygViewer::saveSettings() {
    PortableSettings s("StreamControlPlus","KevcygViewer");
    s.setValue("url",urlEdit->text()); s.setValue("name",nameEdit->text()); s.setValue("outputPath",outputPath);
    for(auto it=overrides.cbegin();it!=overrides.cend();++it) s.setValue("override/"+it.key(),it.value()->text());
}
void KevcygViewer::join() {
    const QUrl page(urlEdit->text().trimmed()); const QUrl host(QUrlQuery(page).queryItemValue("host",QUrl::FullyDecoded));
    if(page.scheme()!="https" || page.host().isEmpty() || host.scheme()!="wss" || host.host().isEmpty() || !host.userInfo().isEmpty() || nameEdit->text().trimmed().isEmpty()){wanted=false;status->setText(tr("Enter an HTTPS board link with a wss host and a spectator name."));return;}
    reconnect->stop(); upstream->abort(); reconnect->stop(); QNetworkRequest req(host); QUrl origin;origin.setScheme(page.scheme());origin.setHost(page.host());if(page.port()!=-1)origin.setPort(page.port());req.setRawHeader("Origin",origin.toString(QUrl::RemovePath|QUrl::RemoveQuery|QUrl::RemoveFragment).toUtf8());status->setText(tr("Connecting…"));upstream->open(req);
}
void KevcygViewer::publish() {
    if(teamScores) teamScores->updateScores();
    if(board.size()!=25)return;
    const QRegularExpression hex("^#[0-9a-fA-F]{6}$"); QMap<QString,QString> mapping;
    for(auto it=kevcygDefaults.cbegin();it!=kevcygDefaults.cend();++it) {
        const QString base=it.value().toLower(); const QString over=overrides.value(it.key())->text().trimmed();
        if(!hex.match(over).hasMatch()) { status->setText(tr("Invalid %1 color: use #RRGGBB.").arg(it.key())); return; }
        mapping.insert(base,over);
    }
    QJsonArray display;QString html=ViewerAssets::htmlStart(QStringLiteral("kevcyg"),server->serverPort(),browserKey);
    for(int i=0;i<25;++i){const QJsonObject item=board[i].toObject();const QString name=item.value("name").toString();const QString original=item.value("color").toString();const QString color=mapping.value(original.toLower(),original);const QString background=original.compare(QStringLiteral("#101010"),Qt::CaseInsensitive)==0 ? QString() : color;cells[i]->setText(name);cells[i]->setStyleSheet("border:1px solid #888; color:white; background:"+color+";");QJsonObject d;d.insert("name",name);d.insert("background",background);display.append(d);html+="<div class=\"cell\" style=\"background:"+background+"\">"+name.toHtmlEscaped()+"</div>";}
    lastFrame=QString::fromUtf8(QJsonDocument(display).toJson(QJsonDocument::Compact));for(auto *c:clients)if(c->state()==QAbstractSocket::ConnectedState)c->sendTextMessage(lastFrame);
    html += ViewerAssets::htmlEnd(QStringLiteral("kevcyg"));
    if(!server->isListening()){status->setText(tr("Local board server unavailable."));return;}if(outputPath.isEmpty()){status->setText(tr("Board updated. Choose an HTML output."));return;}QString assetError;
    if(!ViewerAssets::ensure(outputPath,QStringLiteral("kevcyg"),&assetError)){status->setText(tr("Cannot prepare board assets: %1").arg(assetError));return;}
    QSaveFile file(outputPath);if(!file.open(QIODevice::WriteOnly)){status->setText(tr("Cannot write HTML: %1").arg(file.errorString()));return;}const QByteArray bytes=html.toUtf8();if(file.write(bytes)!=bytes.size()||!file.commit()){status->setText(tr("Could not save HTML output."));return;}status->setText(tr("Board updated at %1.").arg(QDateTime::currentDateTime().toString("HH:mm:ss")));
}
