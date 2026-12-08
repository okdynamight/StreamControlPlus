#pragma once
#include <QDialog>
#include <QJsonArray>
#include <QMap>
class BingoTeams;
class QLabel;
class QLineEdit;
class QTimer;
class QWebSocket;
class QWebSocketServer;
class KevcygViewer : public QDialog {
public:
    explicit KevcygViewer(QWidget *parent = nullptr);
private:
    BingoTeams *teamScores = nullptr;
    void join();
    void publish();
    void saveSettings();
    QLineEdit *urlEdit, *nameEdit;
    QLabel *status, *outputLabel;
    QList<QLabel *> cells;
    QMap<QString, QLineEdit *> overrides;
    QWebSocket *upstream;
    QWebSocketServer *server;
    QList<QWebSocket *> clients;
    QTimer *reconnect;
    QJsonArray board;
    QString outputPath, browserKey, lastFrame;
    bool wanted = false, scoreBoardFresh = false;
};
