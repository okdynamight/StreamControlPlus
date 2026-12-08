#include "twitchbroadcastdialog.h"
#include <QComboBox>
#include <QDesktopServices>
#include <QRegularExpression>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include "../portablesettings.h"
#include <QShowEvent>
#include <QUrlQuery>
#include <QVBoxLayout>

TwitchBroadcastDialog::TwitchBroadcastDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(tr("Twitch broadcast")); resize(560, 350);
    network = new QNetworkAccessManager(this);
    auto *layout = new QVBoxLayout(this);
    auto *note = new QLabel(tr("Broadcaster user token: channel:manage:broadcast for title/category, channel:edit:commercial for ads, and channel:read:subscriptions for the tracker. The token is saved without encryption in streamcontrol-keys.json beside the application."), this);
    note->setWordWrap(true); layout->addWidget(note);
    auto *form = new QFormLayout;
    PortableSettings settings(QStringLiteral("StreamControlPlus"), QStringLiteral("TwitchPoints"));
    auto *clientIdEdit = new QLineEdit(this);
    clientIdEdit->setPlaceholderText(tr("Twitch developer application client ID"));
    clientIdEdit->setText(settings.value("clientId").toString());
    connect(clientIdEdit, &QLineEdit::textEdited, this, [](const QString &value) {
        PortableSettings saved(QStringLiteral("StreamControlPlus"), QStringLiteral("TwitchPoints"));
        saved.setValue("clientId", value.trimmed());
    });
    auto *authorizeButton = new QPushButton(tr("Open Twitch authorization"), this);
    auto *clientRow = new QHBoxLayout;
    clientRow->addWidget(clientIdEdit); clientRow->addWidget(authorizeButton);
    form->addRow(tr("Client ID"), clientRow);
    connect(authorizeButton, &QPushButton::clicked, this, [this, clientIdEdit] {
        const QString clientId = clientIdEdit->text().trimmed();
        if (!QRegularExpression(QStringLiteral("^[A-Za-z0-9]+$")).match(clientId).hasMatch()) {
            status->setText(tr("Enter your Twitch application client ID first.")); return;
        }
        QUrl url(QStringLiteral("https://id.twitch.tv/oauth2/authorize"));
        QUrlQuery query;
        query.addQueryItem(QStringLiteral("response_type"), QStringLiteral("token"));
        query.addQueryItem(QStringLiteral("client_id"), clientId);
        query.addQueryItem(QStringLiteral("redirect_uri"), QStringLiteral("http://localhost:3000"));
        query.addQueryItem(QStringLiteral("scope"), QStringLiteral("channel:manage:broadcast channel:edit:commercial channel:read:subscriptions"));
        url.setQuery(query);
        if (!QDesktopServices::openUrl(url)) {
            status->setText(tr("Could not open a browser. Check your default browser settings.")); return;
        }
        status->setText(tr("After authorizing, copy access_token from the redirect address into Access token. Register http://localhost:3000 as an OAuth redirect URL in Twitch."));
    });
    tokenEdit = new QLineEdit(this); tokenEdit->setEchoMode(QLineEdit::Password);
    tokenEdit->setText(settings.value("token").toString());
    connect(tokenEdit, &QLineEdit::textEdited, this, [](const QString &value) {
        PortableSettings saved(QStringLiteral("StreamControlPlus"), QStringLiteral("TwitchPoints")); saved.setValue("token", value);
    });
    form->addRow(tr("Access token"), tokenEdit);
    titleEdit = new QLineEdit(this); titleEdit->setMaxLength(140); form->addRow(tr("New stream title"), titleEdit);
    categorySearch = new QLineEdit(this); categorySearch->setPlaceholderText(tr("Search Twitch categories"));
    searchButton = new QPushButton(tr("Search"), this);
    auto *searchRow = new QHBoxLayout; searchRow->addWidget(categorySearch); searchRow->addWidget(searchButton);
    form->addRow(tr("Category search"), searchRow);
    categoryResults = new QComboBox(this); categoryResults->addItem(tr("Leave category unchanged"), QString());
    form->addRow(tr("Category"), categoryResults);
    lengthEdit = new QComboBox(this); for (int s = 30; s <= 180; s += 30) lengthEdit->addItem(tr("%1 seconds").arg(s), s);
    form->addRow(tr("Ad length"), lengthEdit); layout->addLayout(form);
    updateButton = new QPushButton(tr("Update title / category"), this);
    adButton = new QPushButton(tr("Run ad now"), this); layout->addWidget(updateButton); layout->addWidget(adButton);
    status = new QLabel(tr("Enter a title or select a category to update. Ads run immediately when Twitch accepts the request."), this);
    status->setWordWrap(true); layout->addWidget(status);
    connect(updateButton, &QPushButton::clicked, this, [this] { runAction(Action::Update); });
    connect(searchButton, &QPushButton::clicked, this, [this] { runAction(Action::Search); });
    connect(adButton, &QPushButton::clicked, this, [this] { runAction(Action::Commercial); });
}

void TwitchBroadcastDialog::showEvent(QShowEvent *event) {
    QDialog::showEvent(event);
    PortableSettings saved(QStringLiteral("StreamControlPlus"), QStringLiteral("TwitchPoints"));
    tokenEdit->setText(saved.value("token").toString());
}

void TwitchBroadcastDialog::runAction(Action action) {
    if (busy) return;
    const QString token = tokenEdit->text().trimmed();
    const QString title = titleEdit->text().trimmed();
    const QString category = categoryResults->currentData().toString();
    const QString search = categorySearch->text().trimmed();
    const int length = lengthEdit->currentData().toInt();
    if (token.isEmpty() || token.contains('\n') || token.contains('\r')) { status->setText(tr("Enter a broadcaster access token.")); return; }
    if (action == Action::Update && title.isEmpty() && category.isEmpty()) { status->setText(tr("Enter a title or select a category.")); return; }
    if (action == Action::Search && search.isEmpty()) { status->setText(tr("Enter a category name to search.")); return; }
    busy = true; updateButton->setEnabled(false); searchButton->setEnabled(false); adButton->setEnabled(false);
    status->setText(tr("Validating token…"));
    auto finish = [this](const QString &message) { busy = false; updateButton->setEnabled(true); searchButton->setEnabled(true); adButton->setEnabled(true); status->setText(message); };
    QNetworkRequest validation(QUrl(QStringLiteral("https://id.twitch.tv/oauth2/validate")));
    validation.setRawHeader("Authorization", QByteArray("Bearer ") + token.toUtf8()); validation.setTransferTimeout(15000);
    validation.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    auto *reply = network->get(validation);
    connect(reply, &QNetworkReply::finished, this, [this, reply, token, title, category, search, length, action, finish] {
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QJsonObject obj = QJsonDocument::fromJson(reply->readAll()).object(); reply->deleteLater();
        const QString id = obj.value("user_id").toString(), client = obj.value("client_id").toString();
        const QString scope = action == Action::Commercial ? QStringLiteral("channel:edit:commercial") : QStringLiteral("channel:manage:broadcast");
        bool permitted = action == Action::Search;
        for (const auto &v : obj.value("scopes").toArray()) if (v.toString() == scope) permitted = true;
        if (code != 200 || id.isEmpty() || client.isEmpty() || obj.value("expires_in").toInt() <= 0 || !permitted) {
            finish(action == Action::Search ? tr("Token validation failed; use a valid broadcaster user token.") : tr("Token invalid or missing permission %1.").arg(scope)); return;
        }
        QUrl url(action == Action::Commercial ? QStringLiteral("https://api.twitch.tv/helix/channels/commercial") :
                 action == Action::Search ? QStringLiteral("https://api.twitch.tv/helix/search/categories") : QStringLiteral("https://api.twitch.tv/helix/channels"));
        QUrlQuery query;
        if (action == Action::Update) query.addQueryItem("broadcaster_id", id);
        if (action == Action::Search) { query.addQueryItem("query", search); query.addQueryItem("first", "50"); }
        url.setQuery(query);
        QJsonObject body;
        if (action == Action::Commercial) { body.insert("broadcaster_id", id); body.insert("length", length); }
        if (action == Action::Update) { if (!title.isEmpty()) body.insert("title", title); if (!category.isEmpty()) body.insert("game_id", category); }
        QNetworkRequest request(url); request.setRawHeader("Authorization", QByteArray("Bearer ") + token.toUtf8());
        request.setRawHeader("Client-Id", client.toUtf8()); request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
        request.setTransferTimeout(15000); request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
        const QByteArray json = QJsonDocument(body).toJson(QJsonDocument::Compact);
        QNetworkReply *result = action == Action::Search ? network->get(request) :
                                action == Action::Commercial ? network->post(request, json) : network->sendCustomRequest(request, "PATCH", json);
        connect(result, &QNetworkReply::finished, this, [this, result, action, finish] {
            const int http = result->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const QJsonDocument document = QJsonDocument::fromJson(result->readAll()); result->deleteLater();
            if (action == Action::Search && http == 200 && document.isObject() && document.object().value("data").isArray()) {
                categoryResults->clear(); categoryResults->addItem(tr("Leave category unchanged"), QString());
                for (const auto &entry : document.object().value("data").toArray()) {
                    const QJsonObject item = entry.toObject(); const QString id = item.value("id").toString(), name = item.value("name").toString();
                    if (!id.isEmpty() && !name.isEmpty()) categoryResults->addItem(name, id);
                }
                finish(tr("Found %1 categories. Select one before updating.").arg(categoryResults->count() - 1)); return;
            }
            if (action == Action::Commercial && http == 200) {
                const QJsonArray entries = document.object().value("data").toArray();
                if (entries.isEmpty()) { finish(tr("Twitch returned an unexpected ad response; verify before retrying.")); return; }
                const QJsonObject ad = entries.first().toObject();
                finish(tr("Ad request accepted: %1 seconds. Retry after %2 seconds.").arg(ad.value("length").toInt()).arg(ad.value("retry_after").toInt())); return;
            }
            if (action == Action::Update && http == 204) { finish(tr("Channel information updated.")); return; }
            finish(action == Action::Commercial ? tr("Ad request failed or was interrupted (HTTP %1). Check Twitch before retrying.").arg(http) : tr("Twitch request failed (HTTP %1).").arg(http));
        });
    });
}
