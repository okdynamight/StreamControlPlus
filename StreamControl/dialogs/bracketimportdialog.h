#pragma once
#include <QDialog>
#include <QList>
#include <QStringList>
#include <QJsonArray>
#include <QJsonObject>
#include <functional>
class QComboBox;
class QLineEdit;
class QLabel;
class QNetworkAccessManager;
class QPushButton;
class QTableWidget;
class QWebSocketServer;
class QWebSocket;

class BracketImportDialog : public QDialog {
public:
    explicit BracketImportDialog(QWidget *parent=nullptr);
private:
    using Reply = std::function<void(const QJsonObject &, const QString &)>;
    void request(const QString &url, const QJsonObject &body, Reply callback);
    void fetchEvent();
    void fetchPools(int page=1);
    void importMatches(int page=1);
    void render();
    void chooseOutput();
    void publish();
    void saveSettings();
    void setBusy(bool value);
    QJsonObject document() const;
    QComboBox *provider, *phase, *pool;
    QLineEdit *url, *token, *highlight, *sceneTitle;
    QString appliedHighlight, appliedTitle;
    QLabel *status, *outputLabel;
    QPushButton *eventButton, *poolButton, *importButton;
    QTableWidget *table;
    QNetworkAccessManager *network;
    QWebSocketServer *server;
    QList<QWebSocket *> clients;
    QJsonArray parryPhases, collected, pending;
    QString outputPath, browserKey, eventName, eventId, poolName, phaseName;
    QString loadedProvider, loadedEvent, loadedPhase, loadedPool;
    QStringList seenGroups, seenMatches;
    int operation=0;
    bool busy=false;
};
