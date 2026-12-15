#ifndef LAB6_MANAGER_WINDOW_H
#define LAB6_MANAGER_WINDOW_H

#include <QMainWindow>
#include <QRect>
#include <QString>

class QCloseEvent;
class QLabel;
class QPlainTextEdit;

/**
 * @brief Головне вікно менеджера системи об'єктів (програма Lab6).
 *
 * Керує запуском, розташуванням, обміном повідомленнями та автоматичним
 * завершенням незалежних програм Object2 (генератор) і Object3 (сортувальник).
 */
class ManagerWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit ManagerWindow(QWidget *parent = nullptr);

    /**
     * @brief Виконує повний автоматичний сеанс взаємодії програм Lab6, Object2 і Object3.
     */
    bool RunSession(int n, double minVal, double maxVal);

    void setTargetScreenGeometry(const QRect &rect);
    void lastWindowGeometries(QRect &outLab6, QRect &outObj2, QRect &outObj3) const;
    QString logText() const;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onStartWorkTriggered();
    void onAboutTriggered();

private:
    void setupUi();
    void setStateIndicator(const QString &stateText, const QString &accentBg,
                           const QString &accentBorder);
    void appendLog(const QString &message);

    bool ensureProcessRunning(const QString &serverName, const QString &exeBaseName,
                              bool *alreadyRunning = nullptr);
    bool isServerAlive(const QString &serverName, int timeoutMs = 150) const;
    bool sendCommand(const QString &serverName, const QString &command,
                     QString *reply = nullptr, int timeoutMs = 5000);
    void sendQuitCommand(const QString &serverName, const QString &appLabel);
    void arrangeWindows(QRect &outLab6, QRect &outObj2, QRect &outObj3) const;

    QLabel *stateLabel_ = nullptr;
    QLabel *processInfoLabel_ = nullptr;
    QPlainTextEdit *logView_ = nullptr;
    QRect screenOverride_;
    QRect lastLab6Rect_;
    QRect lastObj2Rect_;
    QRect lastObj3Rect_;
    int sessionCounter_ = 0;
    bool sessionInProgress_ = false;
};

#endif // LAB6_MANAGER_WINDOW_H
