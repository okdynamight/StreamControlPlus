#pragma once
#include <QDialog>
#include <QJsonArray>
#include <QList>
#include <QMap>
#include <QString>
class BingoTeams;
class QLabel;
class QLineEdit;
class QWebSocket;
class QWebSocketServer;

// Lockout.live connection and output viewer.
class LockoutViewer : public QDialog {
public:
    explicit LockoutViewer(QWidget *parent = nullptr);
private:
    BingoTeams *teamScores = nullptr;
    void applyMessage(const QString &message);
    void connectRoom();
    void socketMessage(const QString &message);
    void chooseOutput();
    void render();
    QLineEdit *serverEdit, *roomEdit, *tokenEdit, *roomCodeEdit, *nameEdit;
    QMap<QString, QLineEdit *> colorEdits;
    QString joinName, joinColor;
    QWebSocket *socket;
    QWebSocketServer *localServer;
    QList<QWebSocket *> browserClients;
    QString browserKey, lastFrame;
    QString sessionId;
    QLabel *status;
    QLabel *outputLabel;
    QList<QLabel *> squares;
    QJsonArray objectives;
    QJsonArray claims;
    QString outputPath;
};
