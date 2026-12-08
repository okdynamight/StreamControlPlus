#include "teamstore.h"
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QStringConverter>

namespace {
QStringList legacyHeader() {
    QStringList h={"team_name", "team_color"};
    for (int i=1;i<=9;++i) h << QString("player_%1").arg(i);
    return h;
}
QStringList header() {
    QStringList h=legacyHeader();
    h << QStringLiteral("team_short");
    return h;
}
bool parse(const QString &text, QList<QStringList> *rows, QString *error) {
    QString value; QStringList row; bool quoted=false, started=false, closed=false;
    for (qsizetype i=0;i<text.size();++i) {
        const QChar c=text.at(i);
        if (quoted) {
            if (c=='"') { if (i+1<text.size() && text.at(i+1)=='"') { value+='"'; ++i; } else {quoted=false;closed=true;} }
            else value+=c;
        } else if (closed && c!=',' && c!='\n' && c!='\r') {
            *error=QStringLiteral("Unexpected character after a quoted CSV field."); return false;
        } else if (c=='"') {
            if(started){*error=QStringLiteral("Unexpected quote in a CSV field.");return false;}
            quoted=true;started=true;
        } else if (c==',' || c=='\n' || c=='\r') {
            row.append(value);value.clear();started=false;closed=false;
            if(c=='\n'||c=='\r') { rows->append(row);row.clear(); if(c=='\r' && i+1<text.size() && text.at(i+1)=='\n') ++i; }
        } else { value+=c;started=true; }
    }
    if(quoted){*error=QStringLiteral("Unterminated quoted CSV field.");return false;}
    if(started||closed||!row.isEmpty()){row.append(value);rows->append(row);}
    return true;
}
QString quote(QString v) { v.replace('"',QStringLiteral("\"\"")); return '"'+v+'"'; }
}
bool TeamStore::read(const QString &path, QList<TeamRecord> *records, QString *error) {
    records->clear(); error->clear();
    if (!QFileInfo::exists(path)) return true;
    QFile file(path);if(!file.open(QIODevice::ReadOnly)){*error=file.errorString();return false;}
    if(file.size()>10*1024*1024){*error=QStringLiteral("Team CSV exceeds 10 MB.");return false;}
    const QByteArray bytes=file.readAll();if(file.error()!=QFileDevice::NoError){*error=file.errorString();return false;}
    QStringDecoder decoder(QStringDecoder::Utf8);QString text=decoder.decode(bytes);
    if(decoder.hasError()){*error=QStringLiteral("Team CSV must be UTF-8.");return false;}
    if(text.startsWith(QChar(0xfeff)))text.remove(0,1);
    QList<QStringList> rows;if(!parse(text,&rows,error))return false;
    if(rows.isEmpty()){*error=QStringLiteral("Team CSV is empty or missing a header.");return false;}
    const QStringList actualHeader=rows.takeFirst();
    const bool legacy=actualHeader==legacyHeader();
    if(!legacy && actualHeader!=header()){*error=QStringLiteral("Team CSV header does not match the expected columns.");return false;}
    QSet<QString> seen;
    for(int i=0;i<rows.size();++i){const QStringList row=rows.at(i);if(row.size()==1&&row.first().isEmpty())continue;
        if(row.size()!=(legacy?11:12)||row.at(0).trimmed().isEmpty()){*error=QStringLiteral("Invalid team CSV row %1.").arg(i+2);return false;}
        const QString name=row.at(0).trimmed();const QString key=name.toCaseFolded();
        if(seen.contains(key)){*error=QStringLiteral("Duplicate team name: %1").arg(name);return false;}seen.insert(key);
        TeamRecord r;r.name=name;r.color=row.at(1);for(int j=2;j<11;++j)r.players.append(row.at(j));if(!legacy)r.shortName=row.at(11);records->append(r);
    }
    return true;
}
bool TeamStore::write(const QString &path, const QList<TeamRecord> &records, QString *error) {
    error->clear(); QString text;QStringList columns;
    for(const QString &v:header())columns<<quote(v);text+=columns.join(',')+'\n';
    QSet<QString> seen;
    for(const TeamRecord &r:records) {
        const QString name=r.name.trimmed();const QString key=name.toCaseFolded();
        if(name.isEmpty()||seen.contains(key)||r.players.size()!=9){*error=QStringLiteral("Invalid or duplicate team record.");return false;}seen.insert(key);
        QStringList values={name,r.color};values.append(r.players);values.append(r.shortName);columns.clear();for(const QString &v:values)columns<<quote(v);text+=columns.join(',')+'\n';
    }
    QSaveFile file(path);if(!file.open(QIODevice::WriteOnly)){*error=file.errorString();return false;}
    const QByteArray bytes=text.toUtf8();if(file.write(bytes)!=bytes.size()){*error=file.errorString();file.cancelWriting();return false;}
    if(!file.commit()){*error=file.errorString();return false;}return true;
}
