#pragma once
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMap>
#include <QPushButton>
#include <QSaveFile>
#include "../portablesettings.h"
#include <QStandardPaths>
#include <QVBoxLayout>
#include <QWidget>
#include <functional>

// Shared board-score export. Each board cell is counted at most once per team.
class BingoTeams : public QWidget {
public:
    using Counts = QMap<QString, int>;
    BingoTeams(const QString &source, const QList<QPair<QString, QString>> &colors,
               std::function<Counts()> readCounts, std::function<bool()> valid,
               QWidget *parent = nullptr)
        : QWidget(parent), source(source), readCounts(readCounts), valid(valid) {
        auto *v = new QVBoxLayout(this); v->setContentsMargins(0,0,0,0);
        auto *row = new QHBoxLayout; v->addLayout(row);
        one = new QComboBox(this); two = new QComboBox(this);
        one->addItem(tr("Unassigned"), QString()); two->addItem(tr("Unassigned"), QString());
        for (const auto &c : colors) { one->addItem(c.first, c.second); two->addItem(c.first, c.second); }
        PortableSettings s("StreamControlPlus", "BingoScores");
        one->setCurrentIndex(qMax(0, one->findData(s.value(source+"/team1").toString())));
        two->setCurrentIndex(qMax(0, two->findData(s.value(source+"/team2").toString())));
        row->addWidget(new QLabel(tr("Team 1:"),this)); row->addWidget(one);
        row->addWidget(new QLabel(tr("Team 2:"),this)); row->addWidget(two);
        auto *select = new QPushButton(tr("Use scores on dashboard"),this); row->addWidget(select);
        auto *path = new QPushButton(tr("Choose scores JSON…"),this); row->addWidget(path);
        info = new QLabel(this); info->setWordWrap(true); v->addWidget(info);
        auto changed = [this](int) { PortableSettings s("StreamControlPlus","BingoScores"); s.setValue(this->source+"/team1",one->currentData()); s.setValue(this->source+"/team2",two->currentData()); updateScores(); };
        connect(one, qOverload<int>(&QComboBox::currentIndexChanged),this,changed);
        connect(two, qOverload<int>(&QComboBox::currentIndexChanged),this,changed);
        connect(select,&QPushButton::clicked,this,[this]{PortableSettings s("StreamControlPlus","BingoScores");s.setValue("active",this->source);updateScores();});
        connect(path,&QPushButton::clicked,this,[this]{PortableSettings s("StreamControlPlus","BingoScores");QString p=QFileDialog::getSaveFileName(this,tr("Choose bingo scores JSON"),s.value("outputPath").toString(),tr("JSON files (*.json)"));if(p.isEmpty())return;if(!p.endsWith(".json",Qt::CaseInsensitive))p+=".json";s.setValue("outputPath",p);updateScores();});
        updateScores();
    }
    void updateScores() {
        const Counts counts = readCounts(); const bool available=valid();
        const QString a=one->currentData().toString(), b=two->currentData().toString();
        const bool same=!a.isEmpty() && a==b;
        const QString x=available&&!a.isEmpty()&&!same?QString::number(counts.value(a)):QStringLiteral("—");
        const QString y=available&&!b.isEmpty()&&!same?QString::number(counts.value(b)):QStringLiteral("—");
        PortableSettings s("StreamControlPlus","BingoScores");
        const bool active=s.value("active").toString()==source;
        QString path=s.value("outputPath").toString();
        if (path.isEmpty()) { QString dir=QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation); if(!dir.isEmpty() && QDir().mkpath(dir)){path=dir+"/bingo-scores.json";s.setValue("outputPath",path);} }
        QString msg=tr("Board scores: %1 / %2. %3").arg(x,y,active?tr("Dashboard source"):tr("Not selected as dashboard source"));
        if(same)msg+=tr(" Choose two different colors.");
        if(active){
            QJsonObject t1,t2; t1.insert("color",a); t2.insert("color",b);
            t1.insert("score", available&&!a.isEmpty()&&!same ? QJsonValue(counts.value(a)) : QJsonValue(QJsonValue::Null));
            t2.insert("score", available&&!b.isEmpty()&&!same ? QJsonValue(counts.value(b)) : QJsonValue(QJsonValue::Null));
            QJsonObject o; o.insert("source",source);o.insert("available",available&&!same);o.insert("team1",t1);o.insert("team2",t2);o.insert("updatedAt",QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
            QSaveFile f(path);const QByteArray data=QJsonDocument(o).toJson();
            if(path.isEmpty()||!f.open(QIODevice::WriteOnly)||f.write(data)!=data.size()||!f.commit())msg+=tr(" Could not save scores JSON.");
            else msg+=tr(" Scores JSON: %1").arg(path);
        }
        info->setText(msg);
    }
private:
    QString source; std::function<Counts()> readCounts; std::function<bool()> valid;
    QComboBox *one, *two; QLabel *info;
};
