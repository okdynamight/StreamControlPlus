#ifndef BROADCASTCONTROL_H
#define BROADCASTCONTROL_H

#include <QDialog>
#include <QElapsedTimer>
#include <QString>
#include <QJsonObject>

class QLabel;
class QPushButton;
class QSpinBox;
class QTimer;

// Independent local countdown and stateful animation triggers.
class BroadcastControl : public QDialog
{
public:
    explicit BroadcastControl(QWidget *parent = nullptr);
    void showAnimations();
    QJsonObject remoteState() const;
    QString remoteAction(const QString &action, const QJsonObject &args);

private:
    qint64 currentRemaining() const;
    qint64 currentElapsed() const;
    void updateTicker();
    void startRun();
    void pauseRun();
    void stopRun();
    void resetRun();
    void chooseOutput();
    void chooseAnimationOutput();
    void startOrResume();
    void pause();
    void stop();
    void reset();
    void tick();
    void publish();
    void updateDisplay();
    void setStatus(const QString &message);

    QSpinBox *hours;
    QSpinBox *minutes;
    QSpinBox *seconds;
    QPushButton *startButton;
    QPushButton *pauseButton;
    QPushButton *stopButton;
    QPushButton *resetButton;
    QPushButton *runStartButton;
    QPushButton *runPauseButton;
    QPushButton *runStopButton;
    QPushButton *runResetButton;
    QLabel *runLabel;
    QPushButton *animationOne;
    QPushButton *animationTwo;
    QPushButton *animationThree;
    QPushButton *animationFour;
    QPushButton *animationFive;
    QPushButton *animationSix;
    QPushButton *animationSeven;
    QPushButton *animationEight;
    QDialog *animationDialog;
    QLabel *animationOutputLabel;
    QLabel *animationStatusLabel;
    QLabel *timerLabel;
    QLabel *statusLabel;
    QLabel *outputLabel;
    QTimer *ticker;
    QElapsedTimer elapsed;
    QElapsedTimer runClock;
    qint64 elapsedBeforeRun = 0;
    QString runState = QStringLiteral("idle");
    qint64 remainingAtStart = 0;
    QString state = QStringLiteral("idle");
    QString outputPath;
    QString animationOutputPath;
    bool triggerOne = false;
    bool triggerTwo = false;
    bool triggerThree = false;
    bool triggerFour = false;
    bool triggerFive = false;
    bool triggerSix = false;
    bool triggerSeven = false;
    bool triggerEight = false;
    int revisionOne = 0;
    int revisionTwo = 0;
    int revisionThree = 0;
    int revisionFour = 0;
    int revisionFive = 0;
    int revisionSix = 0;
    int revisionSeven = 0;
    int revisionEight = 0;
};

#endif
