#ifndef INTEGRATIONNETWORK_H
#define INTEGRATIONNETWORK_H

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStringList>

// Common, bounded network behavior for optional broadcast integrations.
namespace IntegrationNetwork {
constexpr int transferTimeoutMs = 15000;

inline void configure(QNetworkRequest &request)
{
    // The timeout applies to inactivity during transfer, not total duration.
    request.setTransferTimeout(transferTimeoutMs);
}

inline QString errorMessage(const QNetworkReply *reply, const QByteArray &body)
{
    const QJsonObject object = QJsonDocument::fromJson(body).object();
    const QJsonArray errors = object.value(QStringLiteral("errors")).toArray();
    QStringList messages;
    for (const QJsonValue &error : errors) {
        const QString message = error.isString() ? error.toString()
            : error.toObject().value(QStringLiteral("message")).toString();
        if (!message.isEmpty())
            messages.append(message);
    }
    if (!messages.isEmpty())
        return messages.join(QLatin1Char('\n'));
    // Do not display response bodies: they can contain sensitive information.
    return reply->errorString();
}
}

#endif
