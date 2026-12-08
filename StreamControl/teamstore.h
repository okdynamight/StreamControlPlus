#pragma once
#include <QList>
#include <QString>
#include <QStringList>

struct TeamRecord {
    QString name;
    QString color;
    QString shortName;
    QStringList players; // Exactly nine slots when loaded.
};

namespace TeamStore {
// A missing file is an empty store; malformed data is an error and is never overwritten.
bool read(const QString &path, QList<TeamRecord> *records, QString *error);
bool write(const QString &path, const QList<TeamRecord> &records, QString *error);
}
