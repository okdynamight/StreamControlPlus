#ifndef SC_GDQ_TRACKER_DIALOG_H
#define SC_GDQ_TRACKER_DIALOG_H

#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QFileDialog>
#include <QFileInfo>
#include <QDir>
#include <QSaveFile>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrl>
#include <QTimer>
#include <QSet>
#include <QDateTime>
#include "../portablesettings.h"
#include <functional>
#include <utility>

class GdqTrackerDialog : public QDialog {
public:
    explicit GdqTrackerDialog(std::function<QString()> outputDir, QWidget *parent = nullptr)
        : QDialog(parent), outputDir_(std::move(outputDir)), network_(new QNetworkAccessManager(this)), timer_(new QTimer(this)) {
        setWindowTitle(tr("GDQ Tracker")); resize(560, 160);
        auto *outer = new QVBoxLayout(this);
        auto *buttons = new QHBoxLayout;
        auto *start = new QPushButton(tr("Connect / refresh"), this);
        auto *stop = new QPushButton(tr("Disconnect"), this);
        auto *choose = new QPushButton(tr("Choose output file..."), this);
        buttons->addWidget(start); buttons->addWidget(stop); buttons->addWidget(choose); outer->addLayout(buttons);
        status_ = new QLabel(tr("Enter tracker settings in Widget Settings, then connect."), this); status_->setWordWrap(true); outer->addWidget(status_);
        outputLabel_ = new QLabel(this); outputLabel_->setWordWrap(true); outer->addWidget(outputLabel_);
        PortableSettings settings(QStringLiteral("StreamControlPlus"), QStringLiteral("GDQTracker"));
        outputFile_ = settings.value(QStringLiteral("outputFile")).toString(); updateOutput();
        connect(start, &QPushButton::clicked, this, [this] { startFeed(); });
        connect(stop, &QPushButton::clicked, this, [this] { ++generation_; active_=false; busy_=false; timer_->stop(); status_->setText(tr("Disconnected.")); });
        connect(choose, &QPushButton::clicked, this, [this] { chooseOutput(); });
        timer_->setInterval(60000);
        connect(timer_, &QTimer::timeout, this, [this] { if (active_ && !busy_) refresh(); });
    }
private:
    std::function<QString()> outputDir_;
    QNetworkAccessManager *network_; QTimer *timer_; QLabel *status_, *outputLabel_;
    QString outputFile_, eventId_, username_, password_; QUrl base_;
    QJsonArray events_, bids_, milestones_; QSet<QString> visited_;
    int generation_=0, pages_=0; bool active_=false, busy_=false;
    QString destination() const {
        if (!outputFile_.isEmpty()) return outputFile_;
        const QString dir = outputDir_().trimmed(); return dir.isEmpty() ? QString() : QDir(dir).filePath(QStringLiteral("gdqtracker.json"));
    }
    void updateOutput() { const QString path=destination(); outputLabel_->setText(path.isEmpty()?tr("Choose an output file or set the StreamControl output folder."):tr("Output: %1").arg(path)); }
    void chooseOutput() {
        const QString file=QFileDialog::getSaveFileName(this,tr("Choose GDQ Tracker output"),destination().isEmpty()?QStringLiteral("gdqtracker.json"):destination(),tr("JSON files (*.json)"));
        if(file.isEmpty())return; const QString actual=file.endsWith(QStringLiteral(".json"),Qt::CaseInsensitive)?file:file+QStringLiteral(".json");
        const QString name=QFileInfo(actual).fileName().toLower();
        if(name==QStringLiteral("streamcontrol.json") || name==QStringLiteral("schedule.json") || name==QStringLiteral("utils-broadcast-controls.json") || name==QStringLiteral("tiltify.json")) {status_->setText(tr("Choose a separate file from the other overlay outputs."));return;}
        outputFile_=actual; PortableSettings config(QStringLiteral("StreamControlPlus"),QStringLiteral("GDQTracker")); config.setValue(QStringLiteral("outputFile"),actual); updateOutput();
    }
    void startFeed() {
        ++generation_; active_=false; busy_=false; timer_->stop();
        PortableSettings settings(QStringLiteral("StreamControlPlus"),QStringLiteral("GDQTracker"));
        QUrl input(settings.value(QStringLiteral("baseUrl")).toString().trimmed());
        eventId_=settings.value(QStringLiteral("event")).toString().trimmed();
        username_=settings.value(QStringLiteral("username")).toString().trimmed(); password_=settings.value(QStringLiteral("password")).toString();
        if(!input.isValid() || input.scheme()!=QStringLiteral("https") || input.host().isEmpty() || !input.userInfo().isEmpty() || input.hasQuery() || input.hasFragment()) {status_->setText(tr("Enter an HTTPS tracker API URL without credentials or query parameters in Widget Settings."));return;}
        if(username_.isEmpty()!=password_.isEmpty()) {status_->setText(tr("Enter both username and password, or leave both blank."));return;}
        if(username_.contains(':') || username_.contains('\n') || username_.contains('\r') || password_.contains('\n') || password_.contains('\r')) {status_->setText(tr("Invalid username or password."));return;}
        if(!eventId_.isEmpty()) {bool ok=false;const int id=eventId_.toInt(&ok);if(!ok || id<=0){status_->setText(tr("Event ID must be a positive number, or blank for all events."));return;}eventId_=QString::number(id);}
        QString path=input.path(); if(!path.endsWith('/'))path+='/';
        if(!path.endsWith(QStringLiteral("/api/v2/"))) {status_->setText(tr("Use the tracker API root URL ending in /api/v2/."));return;}
        input.setPath(path); base_=input;
        if(destination().isEmpty()){status_->setText(tr("Choose an output file or set the StreamControl output folder."));return;}
        ++generation_; active_=true; busy_=false; timer_->start(); refresh();
    }
    void refresh() {if(!active_ || busy_)return;busy_=true;events_=QJsonArray();bids_=QJsonArray();milestones_=QJsonArray();visited_.clear();pages_=0;status_->setText(tr("Loading tracker data...")); fetch(base_.resolved(QUrl(QStringLiteral("events/"))),0,generation_);}
    void fail(const QString &message) {busy_=false;status_->setText(message);}
    void fetch(const QUrl &url, int type, int serial) {
        if(!active_ || serial!=generation_)return;
        if(!url.isValid() || url.scheme()!=base_.scheme() || url.host().compare(base_.host(),Qt::CaseInsensitive)!=0 || url.port(443)!=base_.port(443) || !url.userInfo().isEmpty() || !url.path().startsWith(base_.path()) || visited_.contains(url.toString()) || ++pages_>100) {fail(tr("Invalid or excessive tracker pagination; output was not changed."));return;}
        visited_.insert(url.toString()); QNetworkRequest req(url);req.setTransferTimeout(15000);req.setRawHeader("Accept","application/json");req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,QNetworkRequest::ManualRedirectPolicy);
        if(!username_.isEmpty())req.setRawHeader("Authorization", QByteArray("Basic ")+(username_+QStringLiteral(":")+password_).toUtf8().toBase64());
        auto *reply=network_->get(req);
        connect(reply,&QNetworkReply::finished,this,[this,reply,type,serial,url] {
            const int code=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const bool failed=reply->error()!=QNetworkReply::NoError;const QByteArray bytes=reply->readAll();reply->deleteLater();
            if(!active_ || serial!=generation_)return;
            QJsonParseError parse;const QJsonDocument doc=QJsonDocument::fromJson(bytes,&parse);
            if(failed || code!=200 || bytes.size()>10*1024*1024 || parse.error!=QJsonParseError::NoError || !doc.isObject() || !doc.object().value(QStringLiteral("results")).isArray()) {fail(tr("Tracker request failed (HTTP %1). Check the URL, access, and authentication method; previous output was retained.").arg(code));return;}
            const QJsonObject obj=doc.object();for(const QJsonValue &v:obj.value(QStringLiteral("results")).toArray()) {
                if(!v.isObject())continue;const QJsonObject item=v.toObject();
                QJsonValue event=type==0?item.value(QStringLiteral("id")):item.value(QStringLiteral("event"));
                if(event.isObject())event=event.toObject().value(QStringLiteral("id"));
                if(!eventId_.isEmpty() && event.toVariant().toString()!=eventId_)continue;
                if(type==0)events_.append(item);else if(type==1)bids_.append(item);else milestones_.append(item);
            }
            const QJsonValue next=obj.value(QStringLiteral("next"));
            if(next.isString() && !next.toString().isEmpty()){fetch(url.resolved(QUrl(next.toString())),type,serial);return;}
            if(type<2){fetch(base_.resolved(QUrl(type==0?QStringLiteral("bids/"):QStringLiteral("milestones/"))),type+1,serial);return;}
            publish();
        });
    }
    void publish() {
        QJsonObject output;output.insert(QStringLiteral("version"),1);output.insert(QStringLiteral("updated_at"),QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
        output.insert(QStringLiteral("event_id"),eventId_);output.insert(QStringLiteral("events"),events_);output.insert(QStringLiteral("bids"),bids_);output.insert(QStringLiteral("milestones"),milestones_);
        QSaveFile file(destination());const QByteArray bytes=QJsonDocument(output).toJson(QJsonDocument::Indented);
        if(!file.open(QIODevice::WriteOnly) || file.write(bytes)!=bytes.size() || !file.commit()){fail(tr("Could not write tracker output: %1").arg(file.errorString()));return;}
        busy_=false;updateOutput();status_->setText(tr("Updated: %1 events, %2 bids, %3 milestones.").arg(events_.size()).arg(bids_.size()).arg(milestones_.size()));
    }
};
#endif
