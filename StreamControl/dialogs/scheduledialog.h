#ifndef SCHEDULEDIALOG_H
#define SCHEDULEDIALOG_H

#include <QDialog>
#include <QJsonObject>
#include <QList>
#include <QStringList>
#include <functional>

class QLabel;
class QCheckBox;
class QPushButton;
class QNetworkAccessManager;
class QNetworkReply;
class QTimer;

// The schedule is intentionally independent from the layout and player datasets.
class ScheduleDialog : public QDialog
{
public:
    explicit ScheduleDialog(QWidget *parent = nullptr);
    void setApplyToLayoutHandler(std::function<void(const QJsonObject &, bool)> handler);
    void applyCurrent();
    void previousEntry();
    void nextEntry();
    QJsonObject remoteState() const;
    QString remoteAction(const QString &action);

private:
    void chooseSchedule();
    void chooseOutput();
    void chooseGoogleSheet();
    void refreshGoogleSheet();
    void moveSelection(int delta);
    void publish();
    void updateDisplay();
    bool readSchedule(const QString &path, QList<QJsonObject> *records, QString *error) const;

    std::function<void(const QJsonObject &, bool)> applyToLayout;
    QNetworkAccessManager *network;
    QNetworkReply *activeReply = nullptr;
    QTimer *refreshTimer;
    QString sheetUrl;
    QList<QJsonObject> records;
    int currentIndex = -1;
    QString inputPath;
    QString outputPath;
    QCheckBox *autoPublishSheet;
    QLabel *inputLabel;
    QLabel *outputLabel;
    QLabel *currentLabel;
    QLabel *nextLabel;
    QLabel *statusLabel;
    QPushButton *previousButton;
    QPushButton *nextButton;
    QPushButton *publishButton;
    QPushButton *applyButton;
};

#endif
