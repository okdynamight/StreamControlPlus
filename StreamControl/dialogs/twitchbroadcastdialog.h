#pragma once
#include <QDialog>
#include <QString>
class QShowEvent;
class QLineEdit;
class QLabel;
class QComboBox;
class QNetworkAccessManager;
class QPushButton;

class TwitchBroadcastDialog : public QDialog {
public:
    explicit TwitchBroadcastDialog(QWidget *parent = nullptr);
protected:
    void showEvent(QShowEvent *event) override;

private:
    enum class Action { Update, Search, Commercial };
    void runAction(Action action);
    QLineEdit *tokenEdit, *titleEdit, *categorySearch;
    QComboBox *lengthEdit, *categoryResults;
    QLabel *status;
    QPushButton *updateButton, *searchButton, *adButton;
    QNetworkAccessManager *network;
    bool busy = false;
};
