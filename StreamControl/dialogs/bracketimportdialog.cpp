#include "bracketimportdialog.h"
#include <QComboBox>
#include <QDateTime>
#include <QColor>
#include <QBrush>
#include <QDir>
#include <QSignalBlocker>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHeaderView>
#include <QHostAddress>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include "../portablesettings.h"
#include <QTableWidget>
#include <QUrlQuery>
#include <QUuid>
#include <QVBoxLayout>
#include <QtWebSockets/QWebSocket>
#include <QtWebSockets/QWebSocketServer>

namespace {
QString idString(const QJsonValue &v) { return v.isString()?v.toString():v.isDouble()?QString::number(v.toDouble(),'f',0):QString(); }
QString jsonError(const QJsonObject &o) { const QJsonArray errors=o.value("errors").toArray(); return errors.isEmpty()?QString():errors.first().toObject().value("message").toString("API error"); }
QString eventSlug(const QString &text, bool start) {
    const QUrl u(text.trimmed()); if(u.scheme()!="https"||!u.userInfo().isEmpty())return {};
    const QString host=u.host().toLower(); if(start ? (host!="start.gg"&&host!="www.start.gg") : host!="parry.gg") return {};
    const QStringList p=u.path().split('/',Qt::SkipEmptyParts);
    if(start) { if(p.size()<4||p[0]!="tournament"||p[2]!="event")return {}; return QStringLiteral("tournament/")+p[1]+QStringLiteral("/event/")+p[3]; }
    if(p.size()<2)return {}; return p[0]+QStringLiteral("/")+p[1];
}
QString displayName(const QJsonObject &entrant) {
    const QString direct=entrant.value("name").toString(); if(!direct.isEmpty())return direct;
    QStringList names; for(const auto &item:entrant.value("users").toArray()) { const auto user=item.toObject(); QString tag=user.value("gamerTag").toString(); QString sponsor=user.value("sponsorName").toString(); if(!tag.isEmpty())names << (sponsor.isEmpty()?tag:sponsor+" | "+tag); } return names.join(" / ");
}
QJsonObject normalizedSlot(const QString &id,const QString &name,const QJsonValue &score) { QJsonObject o;o.insert("id",id);o.insert("name",name);o.insert("score",score.isDouble()?score:QJsonValue(QJsonValue::Null));return o; }
}

BracketImportDialog::BracketImportDialog(QWidget *parent):QDialog(parent) {
    setWindowTitle(tr("Bracket Import and Preview"));resize(900,700);
    network=new QNetworkAccessManager(this);server=new QWebSocketServer(QStringLiteral("Bracket preview"),QWebSocketServer::NonSecureMode,this);
    browserKey=QUuid::createUuid().toString(QUuid::WithoutBraces);server->listen(QHostAddress::LocalHost,0);
    connect(server,&QWebSocketServer::newConnection,this,[this]{while(server->hasPendingConnections()){auto *c=server->nextPendingConnection();if(!c)continue;if(QUrlQuery(c->requestUrl()).queryItemValue("key")!=browserKey){c->close();c->deleteLater();continue;}clients.append(c);connect(c,&QWebSocket::disconnected,this,[this,c]{clients.removeAll(c);c->deleteLater();});c->sendTextMessage(QString::fromUtf8(QJsonDocument(document()).toJson(QJsonDocument::Compact)));}});
    PortableSettings saved("StreamControlPlus","BracketImport");auto *layout=new QVBoxLayout(this);auto *form=new QFormLayout;
    provider=new QComboBox(this);provider->addItem("Start.gg","startgg");provider->addItem("Parry.gg","parry");provider->setCurrentIndex(qMax(0,provider->findData(saved.value("provider","startgg"))));
    provider->setObjectName(QStringLiteral("bracket-provider-selector"));
    url=new QLineEdit(saved.value(provider->currentData().toString()+"/url").toString(),this);url->setObjectName(QStringLiteral("bracket-event-url"));token=new QLineEdit(saved.value(provider->currentData().toString()+"/token").toString(),this);token->setEchoMode(QLineEdit::Password);token->hide();highlight=new QLineEdit(saved.value("highlight").toString(),this);appliedHighlight=highlight->text().trimmed();sceneTitle=new QLineEdit(saved.value("sceneTitle").toString(),this);appliedTitle=sceneTitle->text().trimmed();
    phase=new QComboBox(this);pool=new QComboBox(this);
    eventButton=new QPushButton(tr("Load event"),this);poolButton=new QPushButton(tr("Load pools"),this);importButton=new QPushButton(tr("Import bracket"),this);auto *out=new QPushButton(tr("Choose HTML output…"),this);auto *applyHighlight=new QPushButton(tr("Apply search"),this);
    auto *eventRow=new QHBoxLayout;provider->setMaximumWidth(120);eventRow->addWidget(provider);eventRow->addWidget(url,1);eventRow->addWidget(eventButton);form->addRow(tr("Event:"),eventRow);
    auto *phaseRow=new QHBoxLayout;phaseRow->addWidget(phase,1);phaseRow->addWidget(poolButton);phaseRow->addWidget(pool,1);phaseRow->addWidget(importButton);form->addRow(tr("Phase / pool:"),phaseRow);
    auto *titleRow=new QHBoxLayout;auto *saveTitle=new QPushButton(tr("Save title"),this);titleRow->addWidget(sceneTitle,1);titleRow->addWidget(saveTitle);form->addRow(tr("Scene title:"),titleRow);
    auto *searchRow=new QHBoxLayout;searchRow->addWidget(highlight,1);searchRow->addWidget(applyHighlight);form->addRow(tr("Highlight player:"),searchRow);layout->addLayout(form);layout->addWidget(out);
    outputPath=saved.value("outputPath").toString();outputLabel=new QLabel(this);outputLabel->setWordWrap(true);layout->addWidget(outputLabel);status=new QLabel(tr("Load an event to begin."),this);status->setWordWrap(true);layout->addWidget(status);
    table=new QTableWidget(this);table->setColumnCount(5);table->setHorizontalHeaderLabels({tr("Round"),tr("Player 1"),tr("Score"),tr("Player 2"),tr("Score")});table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);table->setEditTriggers(QAbstractItemView::NoEditTriggers);layout->addWidget(table,1);
    connect(phase,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{pool->clear();});
    connect(eventButton,&QPushButton::clicked,this,[this]{fetchEvent();});connect(poolButton,&QPushButton::clicked,this,[this]{fetchPools();});connect(importButton,&QPushButton::clicked,this,[this]{importMatches();});connect(out,&QPushButton::clicked,this,[this]{chooseOutput();});
    connect(provider,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{PortableSettings s("StreamControlPlus","BracketImport");const QString key=provider->currentData().toString();{QSignalBlocker a(url),b(token);url->setText(s.value(key+"/url").toString());token->setText(s.value(key+"/token").toString());}phase->clear();pool->clear();saveSettings();});connect(url,&QLineEdit::textChanged,this,[this]{phase->clear();pool->clear();saveSettings();status->setText(tr("Load the event to select a phase."));});connect(token,&QLineEdit::textChanged,this,[this]{saveSettings();});connect(applyHighlight,&QPushButton::clicked,this,[this]{appliedHighlight=highlight->text().trimmed();saveSettings();render();publish();});connect(highlight,&QLineEdit::returnPressed,applyHighlight,&QPushButton::click);connect(saveTitle,&QPushButton::clicked,this,[this]{appliedTitle=sceneTitle->text().trimmed();saveSettings();publish();});connect(sceneTitle,&QLineEdit::returnPressed,saveTitle,&QPushButton::click);outputLabel->setText(outputPath.isEmpty()?tr("No HTML output selected"):tr("HTML output: %1").arg(outputPath));
}
void BracketImportDialog::saveSettings(){PortableSettings s("StreamControlPlus","BracketImport");s.setValue("provider",provider->currentData());const QString key=provider->currentData().toString();s.setValue(key+"/url",url->text());s.setValue("highlight",appliedHighlight);s.setValue("sceneTitle",appliedTitle);s.setValue("outputPath",outputPath);}
void BracketImportDialog::setBusy(bool value){busy=value;for(QWidget *w : {static_cast<QWidget*>(provider),static_cast<QWidget*>(url),static_cast<QWidget*>(token),static_cast<QWidget*>(phase),static_cast<QWidget*>(pool),static_cast<QWidget*>(eventButton),static_cast<QWidget*>(poolButton),static_cast<QWidget*>(importButton)})w->setEnabled(!value);}
void BracketImportDialog::request(const QString &address,const QJsonObject &body,Reply callback) {
    QNetworkRequest req{QUrl(address)};req.setHeader(QNetworkRequest::ContentTypeHeader,"application/json");req.setTransferTimeout(20000);req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::ManualRedirectPolicy);
    PortableSettings credentials("StreamControlPlus","BracketImport"); const QByteArray secret=credentials.value(provider->currentData().toString()+"/token").toString().trimmed().toUtf8();if(provider->currentData().toString()=="startgg")req.setRawHeader("Authorization","Bearer "+secret);else req.setRawHeader("X-API-KEY",secret);
    auto *reply=network->post(req,QJsonDocument(body).toJson(QJsonDocument::Compact));const int current=operation;
    connect(reply,&QNetworkReply::finished,this,[this,reply,current,callback]{const int code=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();const auto err=reply->error();const QByteArray bytes=reply->readAll();reply->deleteLater();if(current!=operation)return;
        if(err!=QNetworkReply::NoError||code<200||code>=300){callback({},tr("Request failed (HTTP %1). Check connection and credentials.").arg(code));return;}
        QJsonParseError parse;auto doc=QJsonDocument::fromJson(bytes,&parse);if(parse.error!=QJsonParseError::NoError||!doc.isObject()){callback({},tr("Invalid JSON response."));return;}const auto o=doc.object();const QString error=jsonError(o);if(!error.isEmpty()){callback({},error);return;}callback(o,{});});
}
void BracketImportDialog::fetchEvent() {
    if(busy)return;const bool start=provider->currentData().toString()=="startgg";const QString slug=eventSlug(url->text(),start);PortableSettings credentials("StreamControlPlus","BracketImport");if(slug.isEmpty()||credentials.value(provider->currentData().toString()+"/token").toString().trimmed().isEmpty()){status->setText(tr("Enter a valid event URL and set the API key in Widget Settings → Bracket."));return;}
    ++operation;setBusy(true);phase->clear();pool->clear();parryPhases={};status->setText(tr("Loading event…"));
    QJsonObject body;QString endpoint;
    if(start){endpoint="https://api.start.gg/gql/alpha";body.insert("query","query($slug:String!){event(slug:$slug){id name phases{id name}}}");body.insert("variables",QJsonObject{{"slug",slug}});}
    else {endpoint="https://grpcweb.parry.gg/parrygg.services.TournamentService/GetTournament";body.insert("tournamentSlug",slug.section('/',0,0));}
    request(endpoint,body,[this,start,slug](const QJsonObject &response,const QString &error){setBusy(false);if(!error.isEmpty()){status->setText(error);return;}
        QJsonObject ev;if(start)ev=response.value("data").toObject().value("event").toObject();else{const auto events=response.value("tournament").toObject().value("events").toArray();for(const auto &v:events)if(v.toObject().value("slug").toString()==slug.section('/',1,1)){ev=v.toObject();break;}}
        if(ev.isEmpty()){status->setText(tr("Event not found in response."));return;}eventName=ev.value("name").toString();eventId=idString(ev.value("id"));const auto phases=ev.value("phases").toArray();parryPhases=phases;
        for(const auto &v:phases){const auto p=v.toObject();const QString id=idString(p.value("id"));QString label=p.value("name").toString();if(label.isEmpty())label=p.value("slug").toString();if(!id.isEmpty())phase->addItem(label,id);}
        status->setText(phase->count()?tr("Choose a phase, then load pools."):tr("No phases returned."));});
}
void BracketImportDialog::fetchPools(int page) {
    if(page==1){if(busy||phase->currentData().toString().isEmpty())return;++operation;setBusy(true);pool->clear();seenGroups.clear();phaseName=phase->currentText();status->setText(tr("Loading pools…"));}
    if(provider->currentData().toString()=="parry") {const QString id=phase->currentData().toString();for(const auto &v:parryPhases){const auto p=v.toObject();if(idString(p.value("id"))!=id)continue;for(const auto &b:p.value("brackets").toArray()){const auto x=b.toObject();if(!x.value("id").toString().isEmpty())pool->addItem(x.value("slug").toString(),x.value("id").toString());}}setBusy(false);status->setText(tr("Loaded %1 pools/brackets.").arg(pool->count()));return;}
    QJsonObject body{{"query","query($id:ID!,$page:Int!){phase(id:$id){phaseGroups(query:{page:$page,perPage:50}){pageInfo{total} nodes{id displayIdentifier}}}}"},{"variables",QJsonObject{{"id",phase->currentData().toString()},{"page",page}}}};
    request("https://api.start.gg/gql/alpha",body,[this,page](const QJsonObject &res,const QString &error){if(!error.isEmpty()){setBusy(false);pool->clear();status->setText(error);return;}const auto groups=res.value("data").toObject().value("phase").toObject().value("phaseGroups").toObject();const auto nodes=groups.value("nodes").toArray();if(groups.isEmpty()||!groups.value("pageInfo").toObject().value("total").isDouble()){setBusy(false);pool->clear();status->setText(tr("Unexpected pool response."));return;}
        for(const auto &v:nodes){const auto p=v.toObject();QString id=idString(p.value("id"));if(id.isEmpty()||seenGroups.contains(id)){setBusy(false);pool->clear();status->setText(tr("Invalid or duplicate pool data."));return;}seenGroups<<id;pool->addItem(p.value("displayIdentifier").toString(),id);}
        int total=groups.value("pageInfo").toObject().value("total").toInt();if(seenGroups.size()<total&&!nodes.isEmpty()&&page<100){fetchPools(page+1);return;}setBusy(false);if(seenGroups.size()!=total){pool->clear();status->setText(tr("Incomplete pool data; try again."));return;}status->setText(tr("Loaded %1 pools.").arg(pool->count()));});
}
void BracketImportDialog::importMatches(int page) {
    if(page==1){if(busy||pool->currentData().toString().isEmpty())return;++operation;setBusy(true);pending={};seenMatches.clear();poolName=pool->currentText();phaseName=phase->currentText();status->setText(tr("Importing bracket…"));}
    const bool start=provider->currentData().toString()=="startgg";QJsonObject body;QString endpoint;
    if(start){endpoint="https://api.start.gg/gql/alpha";body={{"query","query($id:ID!,$page:Int!){phaseGroup(id:$id){id displayIdentifier sets(page:$page,perPage:40,sortType:STANDARD){pageInfo{total} nodes{id fullRoundText slots{id prereqId prereqType prereqPlacement entrant{id name} standing{stats{score{value}}}}}}}}"},{"variables",QJsonObject{{"id",pool->currentData().toString()},{"page",page}}}};}
    else {endpoint="https://grpcweb.parry.gg/parrygg.services.BracketService/GetBracket";body.insert("id",pool->currentData().toString());}
    request(endpoint,body,[this,start,page](const QJsonObject &res,const QString &error){
        if(!error.isEmpty()){setBusy(false);pending={};status->setText(error);return;}
        if(start){const auto group=res.value("data").toObject().value("phaseGroup").toObject();const auto sets=group.value("sets").toObject();const auto nodes=sets.value("nodes").toArray();
            if(sets.isEmpty()||!sets.value("pageInfo").toObject().value("total").isDouble()){setBusy(false);pending={};status->setText(tr("Unexpected Start.gg match response."));return;}
            for(const auto &v:nodes){const auto m=v.toObject();const QString id=idString(m.value("id"));if(id.isEmpty()||seenMatches.contains(id)){setBusy(false);pending={};status->setText(tr("Invalid or duplicate match data."));return;}seenMatches<<id;QJsonArray matchSlots;QStringList predecessors;QJsonArray predecessorPlacements;
                for(const auto &sv:m.value("slots").toArray()){const auto slot=sv.toObject(), entrant=slot.value("entrant").toObject();const auto score=slot.value("standing").toObject().value("stats").toObject().value("score").toObject().value("value");matchSlots.append(normalizedSlot(idString(entrant.value("id")),entrant.value("name").toString(),score));const QString type=slot.value("prereqType").toString();predecessors.append(type.compare("set",Qt::CaseInsensitive)==0?idString(slot.value("prereqId")):QString());predecessorPlacements.append(slot.value("prereqPlacement"));}
                if(matchSlots.size()>2){setBusy(false);pending={};status->setText(tr("Matches with more than two slots are not supported; previous output retained."));return;}while(matchSlots.size()<2)matchSlots.append(normalizedSlot({}, {}, {}));QJsonObject item;item.insert("id",id);item.insert("round",m.value("fullRoundText"));item.insert("slots",matchSlots);if(!predecessors.value(0).isEmpty()){item.insert("previous1",predecessors.value(0));item.insert("previousPlacement1",predecessorPlacements.at(0));}if(!predecessors.value(1).isEmpty()){item.insert("previous2",predecessors.value(1));item.insert("previousPlacement2",predecessorPlacements.at(1));}pending.append(item);
            }
            const int total=sets.value("pageInfo").toObject().value("total").toInt();if(seenMatches.size()<total&&!nodes.isEmpty()&&page<100){importMatches(page+1);return;}if(seenMatches.size()!=total){setBusy(false);pending={};status->setText(tr("Incomplete match data; previous output retained."));return;}
        } else {
            const auto b=res.value("bracket").toObject();if(b.isEmpty()||!b.value("matches").isArray()||!b.value("seeds").isArray()){setBusy(false);pending={};status->setText(tr("Unexpected Parry.gg bracket response."));return;}
            QMap<QString,QJsonObject> seeds;for(const auto &sv:b.value("seeds").toArray()){const auto seed=sv.toObject();const auto entrant=seed.value("eventEntrant").toObject().value("entrant").toObject();seeds.insert(seed.value("id").toString(),entrant);}
            QMap<QString,QString> rounds;for(const auto &rv:b.value("rounds").toArray()){const auto r=rv.toObject();rounds.insert(QString::number(r.value("number").toInt())+(r.value("winnersSide").toBool()?"W":"L"),r.value("label").toString());}
            for(const auto &mv:b.value("matches").toArray()){const auto m=mv.toObject();const QString id=m.value("id").toString();if(id.isEmpty()||seenMatches.contains(id)){setBusy(false);pending={};status->setText(tr("Invalid or duplicate Parry.gg match data."));return;}seenMatches<<id;QJsonArray matchSlots;
                const QString roundLabel=rounds.value(QString::number(m.value("round").toInt())+(m.value("winnersSide").toBool()?"W":"L"),tr("Round %1").arg(m.value("round").toInt()));
                bool hasResetEntrant=false;for(const auto &sv:m.value("slots").toArray()){const auto slot=sv.toObject();if(!slot.value("seedId").toString().isEmpty() || slot.value("score").isDouble() || slot.value("state").toString()=="SLOT_STATE_NUMERIC")hasResetEntrant=true;}
                if(roundLabel.contains("grand",Qt::CaseInsensitive) && roundLabel.contains("reset",Qt::CaseInsensitive) && m.value("state").toString()=="MATCH_STATE_PENDING" && !hasResetEntrant)continue;
                for(const auto &sv:m.value("slots").toArray()){const auto slot=sv.toObject();const auto entrant=seeds.value(slot.value("seedId").toString());QJsonValue score=slot.value("score");if(score.isUndefined() && slot.value("state").toString()=="SLOT_STATE_NUMERIC" && !slot.value("seedId").toString().isEmpty())score=0;matchSlots.append(normalizedSlot(entrant.value("id").toString(),displayName(entrant),score));}
                if(matchSlots.size()>2){setBusy(false);pending={};status->setText(tr("Matches with more than two slots are not supported; previous output retained."));return;}while(matchSlots.size()<2)matchSlots.append(normalizedSlot({}, {}, {}));QJsonObject item;item.insert("id",id);item.insert("round",roundLabel);item.insert("slots",matchSlots);item.insert("side",m.value("winnersSide").toBool() ? "winners" : "losers");item.insert("previous1",m.value("prevMatchId1"));item.insert("previous2",m.value("prevMatchId2"));item.insert("winnerNext",m.value("winnersMatchId"));item.insert("loserNext",m.value("losersMatchId"));pending.append(item);
            }
        }
        collected=pending; loadedProvider=provider->currentData().toString();loadedEvent=eventName;loadedPhase=phaseName;loadedPool=poolName;
        setBusy(false);render();status->setText(tr("Imported %1 matches. Choose HTML output if needed.").arg(collected.size()));publish();
    });
}
QJsonObject BracketImportDialog::document() const {QJsonObject o;o.insert("version",1);o.insert("provider",loadedProvider);o.insert("event",loadedEvent);o.insert("phase",loadedPhase);o.insert("pool",loadedPool);o.insert("title",appliedTitle);o.insert("highlight",appliedHighlight);o.insert("matches",collected);return o;}
void BracketImportDialog::render(){table->setRowCount(collected.size());const QString query=appliedHighlight;for(int i=0;i<collected.size();++i){const auto m=collected.at(i).toObject();const auto a=m.value("slots").toArray();const auto p=a.at(0).toObject(),q=a.at(1).toObject();const auto score=[](const QJsonValue &v){return v.isDouble()?QString::number(v.toInt()):QString();};const QStringList values={m.value("round").toString(),p.value("name").toString(),score(p.value("score")),q.value("name").toString(),score(q.value("score"))};for(int j=0;j<values.size();++j){auto *item=new QTableWidgetItem(values[j]);if(!query.isEmpty()&&(j==1||j==3)&&values[j].contains(query,Qt::CaseInsensitive))item->setBackground(QBrush(QColor("#ad7a00")));table->setItem(i,j,item);}}}
void BracketImportDialog::chooseOutput(){QString path=QFileDialog::getSaveFileName(this,tr("Choose bracket HTML"),outputPath.isEmpty()?"bracket.html":outputPath,tr("HTML files (*.html)"));if(path.isEmpty())return;if(!path.endsWith(".html",Qt::CaseInsensitive))path+=".html";outputPath=path;saveSettings();outputLabel->setText(tr("HTML output: %1").arg(path));publish();}
void BracketImportDialog::publish(){if(loadedProvider.isEmpty())return;const QByteArray json=QJsonDocument(document()).toJson(QJsonDocument::Compact);for(auto *c:clients)if(c->state()==QAbstractSocket::ConnectedState)c->sendTextMessage(QString::fromUtf8(json));if(outputPath.isEmpty())return;if(!server->isListening()){status->setText(tr("Local bracket server unavailable; OBS live updates disabled."));return;}
    const QFileInfo outputInfo(outputPath);
    const QString assetFolder = QStringLiteral("utils");
    const QDir outputDir=outputInfo.dir();
    if(!outputDir.mkpath(assetFolder)){status->setText(tr("Could not create utils folder."));return;}
    const QDir assetDir(outputDir.filePath(assetFolder));
    const QString cssPath=assetDir.filePath(QStringLiteral("bracket.css"));
    const QString jsPath=assetDir.filePath(QStringLiteral("bracket.js"));
    const auto createDefault=[this](const QString &path,const QByteArray &content) {
        if(QFileInfo::exists(path)){if(QFileInfo(path).isFile())return true;status->setText(tr("Bracket asset path is not a file: %1").arg(path));return false;}
        QFile file(path);
        if(!file.open(QIODevice::WriteOnly | QIODevice::NewOnly)){
            if(QFileInfo::exists(path) && QFileInfo(path).isFile())return true;
            status->setText(tr("Could not create bracket asset: %1").arg(file.errorString()));return false;
        }
        if(file.write(content)!=content.size() || !file.flush()){
            const QString error=file.errorString();file.close();file.remove();
            status->setText(tr("Could not write bracket asset: %1").arg(error));return false;
        }
        file.close();return true;
    };
    const QByteArray defaultCss=QByteArray(R"CSS(html,
body {
  margin:0;
  width:100%;
  height:100%;
  overflow:hidden;
  background:transparent;
  color:white;
  font:16px Arial;
}

.viewport {
  position:fixed;
  inset:10px;
  overflow:hidden;
}

.canvas {
  position:absolute;
  left:0;
  top:0;
  transform-origin:top left;
}

.title {
  position:absolute;
  left:0;
  top:0;
  right:0;
  box-sizing:border-box;
  height:36px;
  padding:5px 0;
  font-size:22px;
  white-space:nowrap;
  overflow:hidden;
  text-overflow:ellipsis;
}

.rounds {
  position:relative;
  min-height:100px;
}

.match {
  --match-border:#aaa;
  box-sizing:border-box;
  border:1px solid var(--match-border);
  background:#202020;
  padding:0;
  position:absolute;
  width:260px;
  height:70px;
  z-index:1;
}

.player {
  display:flex;
  align-items:center;
  gap:10px;
  height:34px;
  box-sizing:border-box;
  line-height:18px;
  white-space:nowrap;
}

.name-area {
  position:relative;
  display:flex;
  align-items:center;
  flex:1;
  min-width:0;
  height:100%;
  margin-left:8px;
}

.player-name {
  display:block;
  min-width:0;
  width:100%;
  overflow:hidden;
  text-overflow:ellipsis;
  white-space:nowrap;
}

.player:first-child .name-area::after {
  content:"";
  position:absolute;
  left:15%;
  width:70%;
  bottom:0;
  height:1px;
  background:var(--match-border);
  opacity:.333;
}

.player-score {
  position:relative;
  flex:none;
  box-sizing:border-box;
  width:36px;
  height:100%;
  background:var(--match-border);
  color:#111;
  display:flex;
  align-items:center;
  justify-content:center;
}

.player:first-child .player-score::after {
  content:"";
  position:absolute;
  left:5%;
  width:90%;
  bottom:0;
  height:1px;
  background:#111;
  opacity:.333;
}

.highlight {
  background:#ad7a00;
}

.section-title {
  position:absolute;
  color:white;
  font-weight:bold;
  font-size:19px;
  white-space:nowrap;
}

.round-title {
  position:absolute;
  color:#ddd;
  font-size:14px;
  white-space:nowrap;
}

.links {
  position:absolute;
  top:0;
  left:0;
  pointer-events:none;
}

.links path {
  fill:none;
  stroke:#aaa;
  stroke-width:2;
}
)CSS");
    const QByteArray defaultJs=QByteArray(R"JS(
const initial = JSON.parse(new TextDecoder().decode(Uint8Array.from(atob(document.querySelector('meta[name=bracket-data]').content), c => c.charCodeAt(0))));
const MATCH_WIDTH = 260;
const MATCH_HEIGHT = 70;
const COLUMN_GAP = 120;
const MATCH_GAP = 72;
const SECTION_GAP = 160;
const SECTION_HEADING_HEIGHT = 54;
const MATCH_PITCH = MATCH_HEIGHT + MATCH_GAP;
const COLUMN_PITCH = MATCH_WIDTH + COLUMN_GAP;

function render(d) {
 const title = document.querySelector('.title');
 title.textContent = d.title || '';
 const root = document.querySelector('.rounds');
 root.replaceChildren();
 const matches = Array.isArray(d.matches) ? d.matches : [];
 const positions = new Map();
 const sections = {winners: [], losers: [], other: []};
 const matchById = new Map(matches.map(m => [String(m.id), m]));
 const laneOf = m => {
  if (m.side === 'winners' || m.side === 'losers') return m.side;
  const round = String(m.round || '').toLowerCase();
  if (round.includes('loser')) return 'losers';
  if (round.includes('winner') || round.includes('grand final')) return 'winners';
  return 'other';
 };
 for (const m of matches) sections[laneOf(m)].push(m);
 function roundRank(label) {
  const s = String(label || '').toLowerCase();
  const n = s.match(/\bround\s*(\d+)\b/);
  if (n) return Number(n[1]);
  if (s.includes('quarter')) return 1000;
  if (s.includes('semi')) return 1001;
  if (s.includes('grand') && s.includes('reset')) return 1004;
  if (s.includes('grand')) return 1003;
  if (s.includes('final')) return 1002;
  return null;
 }
 function roundGroups(list) {
  const groups = new Map();
  for (const m of list) {
   const name = m.round || 'Matches';
   if (!groups.has(name)) groups.set(name, []);
   groups.get(name).push(m);
  }
  return [...groups.entries()].map(([name, items], order) => ({name,items,order,rank:roundRank(name)}))
   .sort((a,b) => a.rank != null && b.rank != null ? a.rank-b.rank || a.order-b.order : a.order-b.order);
 }
 function addText(text, className, x, y) {
  const el = document.createElement('div'); el.className = className;
  el.style.left = x+'px'; el.style.top = y+'px'; el.textContent = text;
  root.appendChild(el);
 }
 const sectionWidths = Object.fromEntries(Object.entries(sections).map(([lane, list]) => [lane, Math.max(0, roundGroups(list).length * COLUMN_PITCH - COLUMN_GAP)]));
 const winnersOffset = Math.max(0, (sectionWidths.losers - sectionWidths.winners) / 2);
 let maxWidth = 0;
 function placeSection(lane, top, heading) {
  const list = sections[lane]; if (!list.length) return top;
  const offset = lane === 'winners' ? winnersOffset : 0;
  addText(heading, 'section-title', offset, top);
  const groups = roundGroups(list); let bottom = top + SECTION_HEADING_HEIGHT;
  for (let col=groups.length-2; col>=0; --col) {
   const next=groups[col+1].items, destinations=new Map();
   next.forEach((m,index)=>[m.previous1,m.previous2].forEach((id,slot)=>{
    if(id!=null&&!destinations.has(String(id)))destinations.set(String(id),[index,slot]);
   }));
   groups[col].items=groups[col].items.map((m,index)=>({m,index,key:destinations.get(String(m.id))}))
    .sort((a,b)=>a.key&&b.key ? a.key[0]-b.key[0]||a.key[1]-b.key[1]||a.index-b.index : a.key ? -1 : b.key ? 1 : a.index-b.index)
    .map(x=>x.m);
  }
  for (let col=0; col<groups.length; col++) {
   const x = offset + col * COLUMN_PITCH;
   addText(groups[col].name, 'round-title', x, top+24);
   const entries = groups[col].items.map((m,index) => {
    const predecessors = [m.previous1,m.previous2].map(id => positions.get(String(id)))
      .filter(p => p && p.lane === lane && p.col < col);
    const desired = predecessors.length ? predecessors.reduce((sum,p)=>sum+p.y,0)/predecessors.length : null;
    return {m,index,desired};
   });
   if (entries.every(e=>e.desired!==null)) entries.sort((a,b)=>a.desired-b.desired || a.index-b.index);
   let nextY = top+SECTION_HEADING_HEIGHT;
   for (const entry of entries) {
    const y = Math.max(nextY, entry.desired == null ? nextY : entry.desired);
    nextY = y + MATCH_PITCH; bottom = Math.max(bottom, y+MATCH_HEIGHT);
    const pos={x,y,lane,col}; positions.set(String(entry.m.id),pos);
    const box=document.createElement('div'); box.className='match';
    box.style.left=x+'px';box.style.top=y+'px';box.title=entry.m.round||'';
    for(const slot of entry.m.slots||[]) {
     const line=document.createElement('div');line.className='player';
     const nameArea=document.createElement('span');nameArea.className='name-area';const name=document.createElement('span');name.className='player-name';name.textContent=slot.name||'TBD';name.title=name.textContent;nameArea.appendChild(name);
     const score=document.createElement('span');score.className='player-score';score.textContent=slot.score==null?'':String(slot.score);
     if(d.highlight && name.textContent.toLocaleLowerCase().includes(String(d.highlight).toLocaleLowerCase())) line.classList.add('highlight');
     line.append(nameArea,score);box.appendChild(line);
    }
    root.appendChild(box);
   }
   maxWidth=Math.max(maxWidth,x+MATCH_WIDTH);
  }
  return bottom;
 }
 let bottom = 0;
 if (sections.winners.length) bottom=placeSection('winners',0,'Winners');
 if (sections.losers.length) {
  const start = sections.winners.length ? bottom+SECTION_GAP : 0;
  bottom=placeSection('losers',start,'Losers');
 }
 if (sections.other.length) bottom=placeSection('other',bottom ? bottom+SECTION_GAP : 0,'Other matches');
 const width=Math.max(240,maxWidth+10),height=Math.max(100,bottom+20);
 root.style.width=width+'px';root.style.height=height+'px';
 const svg=document.createElementNS('http://www.w3.org/2000/svg','svg');
 svg.setAttribute('class','links');svg.setAttribute('width',width);svg.setAttribute('height',height);
 const edges=[];
 for (const m of matches) {
  const to=positions.get(String(m.id));
  for (const [slotIndex,id] of [m.previous1,m.previous2].entries()) {
   if(id==null || !matchById.has(String(id)))continue;
   const source=matchById.get(String(id));const from=positions.get(String(id));
   if(!from || !to || from===to || from.lane!==to.lane || from.col>=to.col)continue;
   const placement=m[slotIndex===0?'previousPlacement1':'previousPlacement2'];
   const advancesWinner=placement!=null ? Number(placement)===1 : source.winnerNext!=null && String(source.winnerNext)===String(m.id);
   if(!advancesWinner)continue;
   if(edges.some(e=>e.target===String(m.id) && e.from===from))continue;
   edges.push({from,to,target:String(m.id)});
  }
 }
 const destinationsByGap=new Map();
 for(const edge of edges){
  const key=edge.from.lane+'|'+edge.from.col+'|'+edge.to.lane+'|'+edge.to.col;
  if(!destinationsByGap.has(key))destinationsByGap.set(key,new Map());
  const dest=destinationsByGap.get(key);if(!dest.has(edge.target))dest.set(edge.target,dest.size);
  edge.gapKey=key;
 }
 for(const edge of edges){
  const {from,to,target}=edge,x1=from.x+MATCH_WIDTH,y1=from.y+MATCH_HEIGHT/2,x2=to.x,y2=to.y+MATCH_HEIGHT/2;
  const dest=destinationsByGap.get(edge.gapKey),fraction=(dest.get(target)+1)/(dest.size+1);
  const mid=x1+(x2-x1)*fraction;
  const path=document.createElementNS('http://www.w3.org/2000/svg','path');
  path.setAttribute('d',`M ${x1} ${y1} H ${mid} V ${y2} H ${x2}`);svg.appendChild(path);
 }
 root.appendChild(svg);
 const canvas=document.querySelector('.canvas');canvas.style.width=width+'px';canvas.style.height=height+'px';
 for(const name of root.querySelectorAll('.player-name')) {
  name.style.fontSize='16px';
  if(name.scrollWidth>name.clientWidth && name.clientWidth>0)name.style.fontSize=Math.max(8,Math.floor(16*name.clientWidth/name.scrollWidth))+'px';
 }
 fitBracket();
}
function fitBracket(){
 const viewport=document.querySelector('.viewport'),canvas=document.querySelector('.canvas');
 const width=parseFloat(canvas.style.width)||1,height=parseFloat(canvas.style.height)||1;
 const availableWidth=viewport.clientWidth, availableHeight=Math.max(0,viewport.clientHeight-36);
 const scale=Math.min(availableWidth/width,availableHeight/height);
 if(Number.isFinite(scale)&&scale>0){
  canvas.style.left=((availableWidth-width*scale)/2)+'px';
  canvas.style.top=(36+(availableHeight-height*scale)/2)+'px';
  canvas.style.transform=`scale(${scale})`;
 }
}
window.addEventListener('resize',fitBracket);

render(initial);function connectBoard(){const ws=new WebSocket('ws://127.0.0.1:' + document.querySelector('meta[name=bracket-port]').content + '/?key=' + encodeURIComponent(document.querySelector('meta[name=bracket-key]').content));ws.onmessage=e=>{try{render(JSON.parse(e.data))}catch(_){}};ws.onclose=()=>setTimeout(connectBoard,2000)}connectBoard();
)JS");
    if(!createDefault(cssPath,defaultCss) || !createDefault(jsPath,defaultJs))return;
    const QString relativeAssets=QString::fromLatin1(QUrl::toPercentEncoding(assetFolder));
    const QString html=QStringLiteral(R"HTML(<!doctype html>
<html><head><meta charset="utf-8">
<meta name="bracket-data" content="%1">
<meta name="bracket-port" content="%2">
<meta name="bracket-key" content="%3">
<link rel="stylesheet" href="%4/bracket.css">
</head><body><div class="viewport"><div class="title"></div><div class="canvas"><div class="rounds"></div></div></div>
<script src="%4/bracket.js"></script></body></html>)HTML")
        .arg(QString::fromLatin1(json.toBase64())).arg(server->serverPort()).arg(browserKey,relativeAssets);
    QSaveFile f(outputPath);if(!f.open(QIODevice::WriteOnly)){status->setText(tr("HTML output failed: %1").arg(f.errorString()));return;}const auto bytes=html.toUtf8();if(f.write(bytes)!=bytes.size()||!f.commit()){status->setText(tr("HTML output failed."));return;}
    const QString jsonPath=QFileInfo(outputPath).dir().filePath(QFileInfo(outputPath).completeBaseName()+".bracket.json");QSaveFile jf(jsonPath);if(!jf.open(QIODevice::WriteOnly)||jf.write(json)!=json.size()||!jf.commit())status->setText(tr("HTML saved but JSON output failed."));
}
