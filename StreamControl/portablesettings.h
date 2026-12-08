#ifndef STREAMCONTROL_PORTABLE_SETTINGS_H
#define STREAMCONTROL_PORTABLE_SETTINGS_H

#include <QCoreApplication>
#include <QDir>
#include <QDomDocument>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QMessageBox>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QVariant>
#include <QStringList>

// Separate portable settings and plaintext credentials beside the executable.
class PortableSettings {
public:
    PortableSettings(const QString &, const QString &group) : group_(group) {}
    static QString path() { return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("streamcontrol-settings.json")); }
    static QString keysPath() { return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("streamcontrol-keys.json")); }
    static bool sensitive(const QString &group, const QString &key) {
        if (group == QStringLiteral("MainSecrets")) return true;
        static const QRegularExpression rx(QStringLiteral("token|password|secret|api.?key|roomcode"), QRegularExpression::CaseInsensitiveOption);
        return rx.match(key).hasMatch();
    }
    static bool initialize(QString *error) {
        QLockFile lock(path() + QStringLiteral(".lock"));
        if (!lock.tryLock(3000)) { if (error) *error = QObject::tr("The portable settings file is locked."); return false; }
        QSettings marker(QStringLiteral("StreamControlPlus"), QStringLiteral("PortableMigration"));
        if (QFile::exists(path())) {
            QJsonObject check;
            if (!read(path(), check, error) || !read(keysPath(), check, error)) return false;
            marker.setValue(QStringLiteral("initialized"), true); marker.sync();
            if (marker.status() != QSettings::NoError) { if (error) *error = QObject::tr("Could not record the migration marker. Existing settings remain unchanged."); return false; }
            return true;
        }
        QJsonObject groups, secretGroups;
        if (!marker.value(QStringLiteral("initialized"), false).toBool()) {
            const QStringList names = {QStringLiteral("BracketImport"), QStringLiteral("LockoutViewer"), QStringLiteral("TwitchPoints"),
                QStringLiteral("Tiltify"), QStringLiteral("Schedule"), QStringLiteral("ScheduleMappings"),
                QStringLiteral("BingoScores"), QStringLiteral("BingoSyncViewer"), QStringLiteral("KevcygViewer"), QStringLiteral("BroadcastControls")};
            for (const QString &name : names) {
                QSettings old(QStringLiteral("StreamControlPlus"), name); QJsonObject values, secrets;
                for (const QString &key : old.allKeys()) {
                    const QJsonValue value = QJsonValue::fromVariant(old.value(key));
                    if (sensitive(name, key)) secrets.insert(key, value); else values.insert(key, value);
                }
                if (!values.isEmpty()) groups.insert(name, values);
                if (!secrets.isEmpty()) secretGroups.insert(name, secrets);
            }
            QStringList paths{QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("settings.xml")), QDir::current().filePath(QStringLiteral("settings.xml"))};
#ifdef Q_OS_MACOS
            paths.prepend(QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath(QStringLiteral("settings.xml")));
#endif
            for (const QString &candidate : paths) {
                QFile legacy(candidate);
                if (legacy.open(QIODevice::ReadOnly | QIODevice::Text)) {
                    QDomDocument doc;
                    if (!doc.setContent(legacy.readAll()) || doc.documentElement().tagName() != QStringLiteral("settings")) {
                        if (error) *error = QObject::tr("The existing settings.xml could not be parsed. It was not changed."); return false;
                    }
                    QJsonObject mainSecrets; scrubXml(doc.documentElement(), QStringList(), mainSecrets);
                    QJsonObject main; main.insert(QStringLiteral("xml"), doc.toString()); groups.insert(QStringLiteral("Main"), main);
                    if (!mainSecrets.isEmpty()) secretGroups.insert(QStringLiteral("MainSecrets"), mainSecrets);
                    break;
                }
            }
        }
        QJsonObject existingSecrets;
        if (!read(keysPath(), existingSecrets, error)) return false;
        QJsonObject merged = existingSecrets.value(QStringLiteral("groups")).toObject();
        // Existing portable credentials always take precedence over legacy values.
        for (const QString &group : secretGroups.keys()) {
            QJsonObject dest = merged.value(group).toObject(); const QJsonObject src = secretGroups.value(group).toObject();
            for (const QString &key : src.keys()) if (!dest.contains(key)) dest.insert(key, src.value(key));
            merged.insert(group, dest);
        }
        existingSecrets.insert(QStringLiteral("groups"), merged);
        QJsonObject root; root.insert(QStringLiteral("version"), 1); root.insert(QStringLiteral("groups"), groups);
        if (!write(keysPath(), existingSecrets, error) || !write(path(), root, error)) return false;
        marker.setValue(QStringLiteral("initialized"), true); marker.sync();
        if (marker.status() != QSettings::NoError) { if (error) *error = QObject::tr("Could not record the migration marker. Existing settings remain unchanged."); return false; }
        return true;
    }
    QVariant value(const QString &key, const QVariant &fallback = QVariant()) const {
        QLockFile lock(path() + QStringLiteral(".lock"));
        if (!lock.tryLock(3000)) { warn(QObject::tr("The settings file is locked.")); return fallback; }
        const QString full = prefix_ + key; QJsonObject root; QString error;
        if (!read(sensitive(group_, full) ? keysPath() : path(), root, &error)) { warn(error); return fallback; }
        const QJsonObject values = root.value(QStringLiteral("groups")).toObject().value(group_).toObject();
        return values.contains(full) ? values.value(full).toVariant() : fallback;
    }
    QStringList allKeys() const {
        QLockFile lock(path() + QStringLiteral(".lock"));
        if (!lock.tryLock(3000)) { warn(QObject::tr("The settings file is locked.")); return {}; }
        QJsonObject root; QString error;
        if (!read(group_ == QStringLiteral("MainSecrets") ? keysPath() : path(), root, &error)) { warn(error); return {}; }
        return root.value(QStringLiteral("groups")).toObject().value(group_).toObject().keys();
    }
    void setValue(const QString &key, const QVariant &value) { update(prefix_ + key, value, false); }
    void remove(const QString &key) { update(prefix_ + key, QVariant(), true); }
    void beginGroup(const QString &group) { prefix_ += group + QLatin1Char('/'); }
private:
    QString group_, prefix_;
    static void scrubXml(QDomElement element, QStringList prefix, QJsonObject &secrets) {
        for (QDomNode node = element.firstChild(); !node.isNull();) {
            QDomNode next = node.nextSibling(); QDomElement child = node.toElement();
            if (!child.isNull()) {
                QStringList name = prefix; name.append(child.tagName());
                if (sensitive(QStringLiteral("Main"), name.join(QLatin1Char('>')))) {
                    secrets.insert(name.join(QLatin1Char('>')), child.text()); element.removeChild(node);
                } else scrubXml(child, name, secrets);
            }
            node = next;
        }
    }
    static void warn(const QString &message) {
        static bool displayed = false;
        if (!displayed) { displayed = true; QMessageBox::warning(nullptr, QObject::tr("Portable settings"), message); }
    }
    static bool read(const QString &filePath, QJsonObject &out, QString *error) {
        QFile file(filePath);
        if (!file.exists()) { out = QJsonObject{{QStringLiteral("version"), 1}, {QStringLiteral("groups"), QJsonObject()}}; return true; }
        if (!file.open(QIODevice::ReadOnly)) { if (error) *error = QObject::tr("Cannot read %1: %2").arg(filePath, file.errorString()); return false; }
        QJsonParseError parse; const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parse);
        if (parse.error != QJsonParseError::NoError || !doc.isObject() || !doc.object().value(QStringLiteral("groups")).isObject()) {
            if (error) *error = QObject::tr("Invalid portable settings file: %1. It was not overwritten.").arg(filePath); return false;
        }
        out = doc.object(); return true;
    }
    static bool write(const QString &filePath, const QJsonObject &root, QString *error) {
        QSaveFile file(filePath); const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
            if (error) *error = QObject::tr("Cannot write %1: %2").arg(filePath, file.errorString()); return false;
        }
        return true;
    }
    void update(const QString &key, const QVariant &value, bool remove) {
        QLockFile lock(path() + QStringLiteral(".lock"));
        if (!lock.tryLock(3000)) { warn(QObject::tr("The settings file is locked.")); return; }
        const QString filePath = sensitive(group_, key) ? keysPath() : path(); QJsonObject root; QString error;
        if (!read(filePath, root, &error)) { warn(error); return; }
        QJsonObject groups = root.value(QStringLiteral("groups")).toObject(); QJsonObject values = groups.value(group_).toObject();
        if (remove) {
            values.remove(key); const QString childPrefix = key + QLatin1Char('/');
            for (const QString &candidate : values.keys()) if (candidate.startsWith(childPrefix)) values.remove(candidate);
        } else values.insert(key, QJsonValue::fromVariant(value));
        groups.insert(group_, values); root.insert(QStringLiteral("groups"), groups);
        if (!write(filePath, root, &error)) warn(error);
    }
};
#endif
