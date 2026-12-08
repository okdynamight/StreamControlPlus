#pragma once
#include <QDialog>
#include <QJsonArray>
#include <QMap>
class QUrl;
class BingoTeams;
class QLabel;
class QLineEdit;
class QNetworkAccessManager;
class QNetworkReply;
class QTimer;
class QWebSocket;
class QWebSocketServer;

class BingoDialog : public QDialog {
public:
    explicit BingoDialog(QWidget *parent = nullptr);
private:
    BingoTeams *teamScores = nullptr;
    void join();
    void disconnectRoom();
    void refresh();
    void openSocket();
    void getSocketKey(const QUrl &url, int session);
    void publishClients();
    void chooseOutput();
    void publish();
    QNetworkAccessManager *network;
    QTimer *timer;
    QTimer *reconnectTimer;
    QWebSocket *upstream;
    QWebSocketServer *localServer;
    QList<QWebSocket *> clients;
    QString socketKey, browserKey, lastFrame;
    bool refreshAgain = false;
    QLineEdit *roomEdit, *nameEdit, *passwordEdit;
    QLabel *status, *outputLabel;
    QList<QLabel *> cells;
    QMap<QString, QLineEdit *> colorEdits;
    QString room, outputPath;
    QJsonArray board;
    bool connected = false, pending = false, scoreBoardFresh = false;
    int generation = 0;
};
