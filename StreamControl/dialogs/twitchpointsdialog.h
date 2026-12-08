#ifndef TWITCHPOINTSDIALOG_H
#define TWITCHPOINTSDIALOG_H

#include <QDialog>
#include <QNetworkRequest>
#include <QString>

class QLabel;
class QShowEvent;
class QLineEdit;
class QNetworkAccessManager;
class QPushButton;
class QTimer;

// Reads the broadcaster subscription count and points; settings persist locally.
class TwitchPointsDialog : public QDialog
{
public:
    explicit TwitchPointsDialog(QWidget *parent = nullptr);

protected:
    void showEvent(QShowEvent *event) override;

private:
    void beginSession();
    void validateToken(bool initial);
    void fetchPoints();
    void disconnectSession(const QString &message);
    void chooseOutput();
    void writeOutput(int points, int subscriptions, const QString &updatedAt);
    QNetworkRequest requestFor(const QUrl &url) const;
    void updateControls();

    QNetworkAccessManager *network;
    QTimer *validationTimer;
    QTimer *refreshTimer;
    QLineEdit *tokenEdit;
    QLabel *statusLabel;
    QLabel *pointsLabel;
    QLabel *outputLabel;
    QPushButton *connectButton;
    QPushButton *disconnectButton;
    QPushButton *refreshButton;
    QString token;
    QString clientId;
    QString broadcasterId;
    QString login;
    QString outputPath;
    int sessionGeneration = 0;
    bool validating = false;
    bool fetching = false;
    bool connected = false;
};

#endif
