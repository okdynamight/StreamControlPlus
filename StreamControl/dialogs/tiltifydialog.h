#ifndef SC_TILTIFY_DIALOG_H
#define SC_TILTIFY_DIALOG_H

#include <QDialog>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QTimer>
#include "../portablesettings.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUrlQuery>
#include <QRegularExpression>
#include <QSaveFile>
#include <QFileDialog>
#include <QDir>
#include <QSignalBlocker>
#include <QDateTime>
#include <QUrl>
#include <QStringList>
#include <QList>
#include <QSet>
#include <utility>
#include <functional>

class TiltifyDialog : public QDialog {
public:
    explicit TiltifyDialog(std::function<QString()> outputPath, QWidget *parent = nullptr)
        : QDialog(parent), outputPath_(std::move(outputPath)), network_(new QNetworkAccessManager(this)), timer_(new QTimer(this)) {
        setWindowTitle(tr("Tiltify")); resize(560, 205);
        auto *outer = new QVBoxLayout(this);
        auto *form = new QFormLayout;
        campaignId_ = new QLineEdit(this);
        campaignType_ = new QComboBox(this);
        campaignType_->addItem(tr("Team campaign"), QStringLiteral("team_campaigns"));
        campaignType_->addItem(tr("Individual campaign"), QStringLiteral("campaigns"));
        form->addRow(tr("Campaign ID"), campaignId_); form->addRow(tr("Campaign type"), campaignType_);
        outer->addLayout(form);
        auto *buttons = new QHBoxLayout;
        auto *connectButton = new QPushButton(tr("Connect / refresh"), this);
        auto *disconnectButton = new QPushButton(tr("Disconnect"), this);
        buttons->addWidget(connectButton); buttons->addWidget(disconnectButton); outer->addLayout(buttons);
        total_ = new QLabel(tr("Total: not loaded"), this); status_ = new QLabel(tr("Not connected"), this);
        status_->setWordWrap(true); outer->addWidget(total_); outer->addWidget(status_);
        auto *outputRow = new QHBoxLayout;
        auto *outputButton = new QPushButton(tr("Choose output file..."), this);
        outputLabel_ = new QLabel(this); outputLabel_->setWordWrap(true);
        outputRow->addWidget(outputButton); outputRow->addWidget(outputLabel_, 1); outer->addLayout(outputRow);
        PortableSettings config(QStringLiteral("StreamControlPlus"), QStringLiteral("Tiltify"));
        outputFile_ = config.value(QStringLiteral("outputFile")).toString();
        updateOutputLabel();
        campaignId_->setText(config.value(QStringLiteral("campaignId")).toString());
        const int idx = campaignType_->findData(config.value(QStringLiteral("campaignType"), QStringLiteral("team_campaigns")).toString());
        if (idx >= 0) campaignType_->setCurrentIndex(idx);
        connect(connectButton, &QPushButton::clicked, this, [this] { start(); });
        connect(disconnectButton, &QPushButton::clicked, this, [this] { disconnectFeed(); });
        connect(timer_, &QTimer::timeout, this, [this] { if (!busy_) begin(); });
        connect(outputButton, &QPushButton::clicked, this, [this] { chooseOutputFile(); });
    }
private:
    struct Job { QString path; QString kind; QString owner; int page = 0; };
    QLineEdit *campaignId_;
    QComboBox *campaignType_;
    QLabel *total_, *status_, *outputLabel_;
    QString outputFile_;
    std::function<QString()> outputPath_;
    QNetworkAccessManager *network_;
    QTimer *timer_;
    QList<Job> jobs_;
    QJsonObject campaign_;
    QJsonArray milestoneData_, targetData_, pollData_;
    QStringList failures_;
    QSet<QString> supportersSeen_, cursorsSeen_, itemsSeen_;
    QString token_, activeId_, activeType_;
    int generation_ = 0, requests_ = 0;
    bool busy_ = false, connected_ = false, hasData_ = false;

    static QString amount(const QJsonValue &v) {
        if (v.isObject()) return amount(v.toObject().value(QStringLiteral("value")));
        if (v.isString()) return v.toString();
        if (v.isDouble()) return QString::number(v.toDouble(), 'f', 2);
        return QString();
    }
    static QString uuid(const QString &s) {
        static const QRegularExpression rx(QStringLiteral("^[0-9a-fA-F]{8}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{12}$"));
        return rx.match(s).hasMatch() ? s : QString();
    }
    void start() {
        const QString id = uuid(campaignId_->text().trimmed());
        PortableSettings config(QStringLiteral("StreamControlPlus"), QStringLiteral("Tiltify"));
        if (config.value(QStringLiteral("clientId")).toString().trimmed().isEmpty() || config.value(QStringLiteral("clientSecret")).toString().isEmpty() || id.isEmpty()) {
            status_->setText(tr("Enter your Tiltify credentials in Widget Settings and a valid campaign ID here.")); return;
        }
        ++generation_; connected_ = true; busy_ = false; token_.clear();
        activeId_ = id; activeType_ = campaignType_->currentData().toString();
        config.setValue(QStringLiteral("campaignId"), id); config.setValue(QStringLiteral("campaignType"), activeType_);
        timer_->start(60000); begin();
    }
    void disconnectFeed() {
        ++generation_; connected_ = false; busy_ = false; token_.clear(); timer_->stop();
        status_->setText(tr("Disconnected. Previously published data has not been refreshed."));
    }
    void begin() {
        if (!connected_ || busy_) return;
        PortableSettings config(QStringLiteral("StreamControlPlus"), QStringLiteral("Tiltify"));
        const QString clientId = config.value(QStringLiteral("clientId")).toString().trimmed();
        const QString clientSecret = config.value(QStringLiteral("clientSecret")).toString();
        if (clientId.isEmpty() || clientSecret.isEmpty()) {
            connected_ = false; timer_->stop();
            status_->setText(tr("Enter your Tiltify credentials in Widget Settings.")); return;
        }
        busy_ = true; hasData_ = false; jobs_.clear(); failures_.clear(); supportersSeen_.clear(); cursorsSeen_.clear(); itemsSeen_.clear(); campaign_ = QJsonObject();
        milestoneData_ = QJsonArray(); targetData_ = QJsonArray(); pollData_ = QJsonArray(); requests_ = 0;
        status_->setText(tr("Connecting to Tiltify..."));
        QNetworkRequest req(QUrl(QStringLiteral("https://v5api.tiltify.com/oauth/token")));
        req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/x-www-form-urlencoded"));
        req.setTransferTimeout(15000); req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
        QUrlQuery form; form.addQueryItem(QStringLiteral("grant_type"), QStringLiteral("client_credentials"));
        form.addQueryItem(QStringLiteral("client_id"), clientId); form.addQueryItem(QStringLiteral("client_secret"), clientSecret);
        form.addQueryItem(QStringLiteral("scope"), QStringLiteral("public"));
        const int generation = generation_;
        auto *reply = network_->post(req, form.toString(QUrl::FullyEncoded).toUtf8());
        connect(reply, &QNetworkReply::finished, this, [this, reply, generation] {
            const int http = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const bool failed = reply->error() != QNetworkReply::NoError;
            const QByteArray bytes = reply->readAll(); reply->deleteLater();
            if (generation != generation_ || !connected_) return;
            const QJsonDocument doc = QJsonDocument::fromJson(bytes);
            token_ = doc.object().value(QStringLiteral("access_token")).toString();
            if (failed || http != 200 || token_.isEmpty()) { busy_ = false; status_->setText(tr("Tiltify authentication failed (HTTP %1). Check your credentials.").arg(http)); return; }
            const QString base = QStringLiteral("/api/public/") + activeType_ + QLatin1Char('/') + activeId_;
            jobs_.append({base, QStringLiteral("campaign"), activeId_, 0});
            for (const QString &kind : {QStringLiteral("milestones"), QStringLiteral("targets"), QStringLiteral("polls")})
                jobs_.append({base + QLatin1Char('/') + kind, kind, activeId_, 0});
            if (activeType_ == QStringLiteral("team_campaigns")) jobs_.append({base + QStringLiteral("/supporting_campaigns"), QStringLiteral("supporters"), activeId_, 0});
            next(generation);
        });
    }
    void next(int generation) {
        if (generation != generation_ || !connected_) return;
        if (jobs_.isEmpty()) { finish(); return; }
        if (++requests_ > 500) { failures_.append(tr("Request limit reached; lists may be incomplete")); jobs_.clear(); finish(); return; }
        const Job job = jobs_.takeFirst();
        QUrl url(QStringLiteral("https://v5api.tiltify.com") + job.path);
        if (url.host() != QStringLiteral("v5api.tiltify.com") || url.scheme() != QStringLiteral("https")) { failures_.append(tr("Invalid API URL")); next(generation); return; }
        QUrlQuery query(url); if (job.kind != QStringLiteral("campaign")) { query.removeAllQueryItems(QStringLiteral("limit")); query.addQueryItem(QStringLiteral("limit"), QStringLiteral("100")); } url.setQuery(query);
        QNetworkRequest req(url); req.setRawHeader("Authorization", QByteArray("Bearer ") + token_.toUtf8());
        req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        req.setTransferTimeout(15000); req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
        auto *reply = network_->get(req);
        connect(reply, &QNetworkReply::finished, this, [this, reply, generation, job] {
            const int http = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const bool failed = reply->error() != QNetworkReply::NoError;
            const QByteArray bytes = reply->readAll(); reply->deleteLater();
            if (generation != generation_ || !connected_) return;
            QJsonParseError parse; const QJsonDocument doc = QJsonDocument::fromJson(bytes, &parse);
            if (failed || http != 200 || parse.error != QJsonParseError::NoError || !doc.isObject()) {
                failures_.append(tr("%1 request failed (HTTP %2)").arg(job.kind).arg(http));
                if (job.kind == QStringLiteral("campaign") || http == 401) { busy_ = false; status_->setText(failures_.join(QStringLiteral("; "))); return; }
                next(generation); return;
            }
            const QJsonObject root = doc.object(); const QJsonValue data = root.value(QStringLiteral("data"));
            if (job.kind == QStringLiteral("campaign")) {
                if (!data.isObject() || data.toObject().value(QStringLiteral("id")).toString().compare(activeId_, Qt::CaseInsensitive) != 0) {
                    busy_ = false; status_->setText(tr("Campaign response did not match the requested ID.")); return;
                }
                campaign_ = data.toObject();
            } else if (!data.isArray()) {
                failures_.append(tr("%1 response was not a list").arg(job.kind));
            } else {
                for (const QJsonValue &value : data.toArray()) {
                    if (!value.isObject()) continue;
                    QJsonObject obj = value.toObject();
                    if (job.kind == QStringLiteral("supporters")) {
                        const QString child = uuid(obj.value(QStringLiteral("id")).toString());
                        if (child.isEmpty()) { failures_.append(tr("A supporting campaign has an invalid ID")); continue; }
                        const QString childKey = child.toLower();
                        if (child.compare(activeId_, Qt::CaseInsensitive) == 0 || supportersSeen_.contains(childKey)) continue;
                        supportersSeen_.insert(childKey);
                        const QString base = QStringLiteral("/api/public/campaigns/") + child;
                        for (const QString &kind : {QStringLiteral("milestones"), QStringLiteral("targets"), QStringLiteral("polls")}) jobs_.append({base + QLatin1Char('/') + kind, kind, child, 0});
                    } else {
                        const QString itemId = obj.value(QStringLiteral("id")).toVariant().toString();
                        const QString itemKey = job.kind + QLatin1Char('|') + job.owner.toLower() + QLatin1Char('|') + itemId;
                        if (!itemId.isEmpty() && itemsSeen_.contains(itemKey)) continue;
                        if (!itemId.isEmpty()) itemsSeen_.insert(itemKey);
                        obj.insert(QStringLiteral("sc_owner_campaign_id"), job.owner);
                        if (job.kind == QStringLiteral("milestones")) milestoneData_.append(obj);
                        else if (job.kind == QStringLiteral("targets")) targetData_.append(obj);
                        else if (job.kind == QStringLiteral("polls")) pollData_.append(obj);
                    }
                }
                const QString after = root.value(QStringLiteral("metadata")).toObject().value(QStringLiteral("after")).toString();
                if (!after.isEmpty()) {
                    const QString cursorKey = job.kind + QLatin1Char('|') + job.owner.toLower() + QLatin1Char('|') + after;
                    if (cursorsSeen_.contains(cursorKey)) failures_.append(tr("Repeated pagination cursor for %1").arg(job.kind));
                    else if (job.page >= 99) failures_.append(tr("Pagination limit reached for %1").arg(job.kind));
                    else {
                        cursorsSeen_.insert(cursorKey);
                        QUrl u(QStringLiteral("https://v5api.tiltify.com") + job.path);
                        QUrlQuery q(u); q.removeAllQueryItems(QStringLiteral("after")); q.addQueryItem(QStringLiteral("after"), after); u.setQuery(q);
                        jobs_.prepend({u.path() + QLatin1Char('?') + u.query(QUrl::FullyEncoded), job.kind, job.owner, job.page + 1});
                    }
                }
            }
            next(generation);
        });
    }
    QString destination() const {
        if (!outputFile_.trimmed().isEmpty()) return outputFile_.trimmed();
        const QString dir = outputPath_().trimmed();
        return dir.isEmpty() ? QString() : QDir(dir).filePath(QStringLiteral("tiltify.json"));
    }
    void updateOutputLabel() {
        const QString path = destination();
        outputLabel_->setText(path.isEmpty() ? tr("No output file selected") : tr("Output: %1").arg(path));
    }
    void chooseOutputFile() {
        const QString chosen = QFileDialog::getSaveFileName(this, tr("Choose Tiltify JSON output"), destination(), tr("JSON files (*.json)"));
        if (chosen.isEmpty()) return;
        outputFile_ = chosen.endsWith(QStringLiteral(".json"), Qt::CaseInsensitive) ? chosen : chosen + QStringLiteral(".json");
        PortableSettings config(QStringLiteral("StreamControlPlus"), QStringLiteral("Tiltify"));
        config.setValue(QStringLiteral("outputFile"), outputFile_);
        updateOutputLabel();
        if (hasData_) publish();
    }
    void finish() {
        busy_ = false;
        if (campaign_.isEmpty()) { status_->setText(tr("No campaign data received.")); return; }
        hasData_ = true;
        status_->setText(failures_.isEmpty() ? tr("Updated; refreshing every 60 seconds") : tr("Partial update: %1").arg(failures_.join(QStringLiteral("; "))));
        publish();
    }
    void publish() {
        if (!hasData_) return;
        QJsonValue totalValue = campaign_.value(QStringLiteral("total_amount_raised"));
        if (totalValue.isUndefined() || totalValue.isNull()) totalValue = campaign_.value(QStringLiteral("amount_raised"));
        const QString total = amount(totalValue);
        const QString currency = totalValue.toObject().value(QStringLiteral("currency")).toString();
        total_->setText(total.isEmpty() ? tr("Total: unavailable") : tr("Total: %1 %2").arg(total, currency));
        QJsonObject out; out.insert(QStringLiteral("campaign"), campaign_); out.insert(QStringLiteral("total"), total); out.insert(QStringLiteral("currency"), currency);
        out.insert(QStringLiteral("milestones"), milestoneData_); out.insert(QStringLiteral("targets"), targetData_); out.insert(QStringLiteral("polls"), pollData_);
        out.insert(QStringLiteral("selected_milestone"), QJsonObject()); out.insert(QStringLiteral("selected_target"), QJsonObject()); out.insert(QStringLiteral("selected_poll"), QJsonObject());
        out.insert(QStringLiteral("updated_at"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate)); out.insert(QStringLiteral("partial"), !failures_.isEmpty());
        out.insert(QStringLiteral("errors"), QJsonArray::fromStringList(failures_));
        const QString path = destination();
        updateOutputLabel();
        if (path.isEmpty()) { status_->setText(tr("Choose an output file to save Tiltify data.")); return; }
        QSaveFile file(path);
        const QByteArray bytes = QJsonDocument(out).toJson(QJsonDocument::Indented);
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
            status_->setText(tr("Could not write the Tiltify output file: %1").arg(file.errorString()));
        } else {
            status_->setText(failures_.isEmpty() ? tr("Updated; refreshing every 60 seconds") : tr("Partial update: %1").arg(failures_.join(QStringLiteral("; "))));
        }
    }
};
#endif
