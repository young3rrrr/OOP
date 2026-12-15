#include "manager_window.h"
#include "ipc_common.h"
#include "param_dialog.h"

#include <QAction>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFileInfo>
#include <QFont>
#include <QGuiApplication>
#include <QLabel>
#include <QLocalSocket>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QScreen>
#include <QStatusBar>
#include <QThread>
#include <QTime>
#include <QVBoxLayout>
#include <QWidget>

ManagerWindow::ManagerWindow(QWidget *parent) : QMainWindow(parent) {
    setupUi();
}

void ManagerWindow::setupUi() {
    setWindowTitle("Lab6 — Менеджер системи об'єктів (Варіант 2)");
    setMinimumSize(360, 420);
    resize(480, 560);
    setStyleSheet(
        "QMainWindow { background-color: #FFFFFF; color: #0F172A; }"
        "QMenuBar { background-color: #F1F5F9; color: #0F172A; border-bottom: 1px solid #CBD5E1; }"
        "QMenuBar::item:selected { background-color: #DBEAFE; color: #0F172A; }"
        "QMenu { background-color: #FFFFFF; color: #0F172A; border: 1px solid #CBD5E1; }"
        "QMenu::item:selected { background-color: #2563EB; color: #FFFFFF; }"
        "QStatusBar { background-color: #F1F5F9; color: #334155; border-top: 1px solid #CBD5E1; }");

    // Меню «Робота»
    QMenu *workMenu = menuBar()->addMenu("Робота");
    QAction *actRun = workMenu->addAction("Ввести параметри та виконати...");
    workMenu->addSeparator();
    QAction *actExit = workMenu->addAction("Вихід");

    connect(actRun, &QAction::triggered, this, &ManagerWindow::onStartWorkTriggered);
    connect(actExit, &QAction::triggered, this, &QWidget::close);

    // Меню «Довідка»
    QMenu *helpMenu = menuBar()->addMenu("Довідка");
    QAction *actAbout = helpMenu->addAction("Про програму");
    connect(actAbout, &QAction::triggered, this, &ManagerWindow::onAboutTriggered);

    // Центральна область із коротким індикатором стану та журналом повідомлень
    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(8);

    stateLabel_ = new QLabel(central);
    stateLabel_->setWordWrap(true);
    QFont stateFont = stateLabel_->font();
    stateFont.setBold(true);
    stateLabel_->setFont(stateFont);
    setStateIndicator("Стан: Очікування команди користувача", "#EFF6FF", "#93C5FD");
    layout->addWidget(stateLabel_);

    processInfoLabel_ = new QLabel(
        "Процеси IPC: Object2 — не підключено | Object3 — не підключено", central);
    processInfoLabel_->setWordWrap(true);
    processInfoLabel_->setStyleSheet("color: #334155; padding: 2px 4px;");
    layout->addWidget(processInfoLabel_);

    auto *logTitle = new QLabel("Журнал станів та обміну повідомленнями:", central);
    logTitle->setStyleSheet("color: #0F172A; font-weight: bold;");
    layout->addWidget(logTitle);

    logView_ = new QPlainTextEdit(central);
    logView_->setReadOnly(true);
    logView_->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    QFont monoFont("DejaVu Sans Mono", 9);
    monoFont.setStyleHint(QFont::Monospace);
    logView_->setFont(monoFont);
    logView_->setStyleSheet(
        "QPlainTextEdit { background-color: #F8FAFC; color: #0F172A; "
        "border: 1px solid #CBD5E1; border-radius: 4px; padding: 4px; }"
        "QScrollBar:vertical { background: #F1F5F9; width: 10px; margin: 0px; }"
        "QScrollBar::handle:vertical { background: #94A3B8; min-height: 24px; border-radius: 4px; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }");
    layout->addWidget(logView_, 1);

    setCentralWidget(central);
    statusBar()->setSizeGripEnabled(false);
    statusBar()->showMessage("Готово. Меню «Робота» для запуску.");
    appendLog("Програму Lab6 (менеджер) запущено. Варіант 2 (Ж = 26).");
}

void ManagerWindow::setStateIndicator(const QString &stateText, const QString &accentBg,
                                      const QString &accentBorder) {
    stateLabel_->setText(stateText);
    stateLabel_->setStyleSheet(
        QString("QLabel { background-color: %1; border: 1px solid %2; "
                "border-radius: 5px; padding: 8px 10px; color: #0F172A; }")
            .arg(accentBg, accentBorder));
}

void ManagerWindow::appendLog(const QString &message) {
    const QString stamp = QTime::currentTime().toString("HH:mm:ss.zzz");
    logView_->appendPlainText(QString("[%1] %2").arg(stamp, message));
}

void ManagerWindow::setTargetScreenGeometry(const QRect &rect) {
    screenOverride_ = rect;
}

void ManagerWindow::lastWindowGeometries(QRect &outLab6, QRect &outObj2, QRect &outObj3) const {
    outLab6 = lastLab6Rect_;
    outObj2 = lastObj2Rect_;
    outObj3 = lastObj3Rect_;
}

QString ManagerWindow::logText() const {
    return logView_->toPlainText();
}

void ManagerWindow::onStartWorkTriggered() {
    ParamDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        RunSession(dlg.elementCount(), dlg.minValue(), dlg.maxValue());
    }
}

void ManagerWindow::onAboutTriggered() {
    QMessageBox::about(
        this,
        "Про програму",
        "Лабораторна робота №6\n"
        "Тема: Побудування програмної системи з множини об'єктів, керованих повідомленнями\n"
        "Варіант 2 (Ж = 26, Ж mod 4 = 2)\n"
        "Виконав: Рубан Олексій Андрійович, група ІМ-54");
}

bool ManagerWindow::isServerAlive(const QString &serverName, int timeoutMs) const {
    QLocalSocket sock;
    sock.connectToServer(serverName);
    if (!sock.waitForConnected(timeoutMs)) {
        return false;
    }
    sock.write("PING\n");
    sock.flush();

    QByteArray replyBuf;
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs) {
        if (sock.bytesAvailable() > 0 || sock.waitForReadyRead(30)) {
            replyBuf.append(sock.readAll());
            if (replyBuf.contains('\n')) {
                break;
            }
        } else if (sock.state() == QLocalSocket::UnconnectedState) {
            break;
        }
    }
    sock.disconnectFromServer();
    return QString::fromUtf8(replyBuf).trimmed() == QLatin1String("PONG");
}

bool ManagerWindow::ensureProcessRunning(const QString &serverName,
                                         const QString &exeBaseName,
                                         bool *alreadyRunning) {
    if (isServerAlive(serverName, 180)) {
        if (alreadyRunning) {
            *alreadyRunning = true;
        }
        appendLog(QString("Програма %1 вже запущена (сервер %2 активний) — "
                          "повторне використання існуючого процесу.")
                      .arg(exeBaseName, serverName));
        return true;
    }

    if (alreadyRunning) {
        *alreadyRunning = false;
    }

    const QDir appDir(QCoreApplication::applicationDirPath());
    QString exePath = appDir.filePath(exeBaseName);
#ifdef Q_OS_WIN
    if (!exePath.endsWith(QLatin1String(".exe"), Qt::CaseInsensitive)) {
        exePath += QLatin1String(".exe");
    }
#endif
    const QFileInfo fi(exePath);
    if (!fi.exists() || !fi.isExecutable()) {
        appendLog(QString("ПОМИЛКА: виконуваний файл не знайдено: %1").arg(exePath));
        return false;
    }

    qint64 childPid = 0;
    if (!QProcess::startDetached(exePath, QStringList(), appDir.absolutePath(), &childPid)) {
        appendLog(QString("ПОМИЛКА: не вдалося запустити процес %1").arg(exePath));
        return false;
    }

    appendLog(QString("Запущено незалежний процес %1 (PID: %2), очікування %3...")
                  .arg(exeBaseName)
                  .arg(childPid)
                  .arg(serverName));

    QElapsedTimer waitTimer;
    waitTimer.start();
    while (waitTimer.elapsed() < 3000) {
        if (isServerAlive(serverName, 100)) {
            appendLog(QString("Сервер %1 готовий до обміну повідомленнями (%2 мс).")
                          .arg(serverName)
                          .arg(waitTimer.elapsed()));
            return true;
        }
        QCoreApplication::processEvents(QEventLoop::AllEvents, 40);
        QThread::msleep(40);
    }

    appendLog(QString("ПОМИЛКА: таймаут очікування готовності %1 (3000 мс).").arg(serverName));
    return false;
}

bool ManagerWindow::sendCommand(const QString &serverName, const QString &command,
                                QString *reply, int timeoutMs) {
    QLocalSocket sock;
    sock.connectToServer(serverName);
    if (!sock.waitForConnected(1000)) {
        appendLog(QString("ПОМИЛКА підключення до %1: %2")
                      .arg(serverName, sock.errorString()));
        return false;
    }

    sock.write((command + "\n").toUtf8());
    sock.flush();

    QByteArray buffer;
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs) {
        if (sock.bytesAvailable() > 0 || sock.waitForReadyRead(40)) {
            buffer.append(sock.readAll());
            const int nlIdx = buffer.indexOf('\n');
            if (nlIdx >= 0) {
                const QString line = QString::fromUtf8(buffer.left(nlIdx)).trimmed();
                if (reply) {
                    *reply = line;
                }
                sock.disconnectFromServer();
                return true;
            }
        } else if (sock.state() == QLocalSocket::UnconnectedState) {
            break;
        }
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    }

    if (!buffer.isEmpty()) {
        const QString line = QString::fromUtf8(buffer).trimmed();
        if (reply) {
            *reply = line;
        }
        return true;
    }

    appendLog(QString("ПОМИЛКА: таймаут відповіді від %1 на команду \"%2\".")
                  .arg(serverName, command));
    return false;
}

void ManagerWindow::sendQuitCommand(const QString &serverName, const QString &appLabel) {
    if (!isServerAlive(serverName, 120)) {
        return;
    }
    QString reply;
    if (sendCommand(serverName, QLatin1String("QUIT"), &reply, 500)) {
        appendLog(QString("Lab6 -> %1: QUIT | відповідь: %2").arg(appLabel, reply));
    }
}

void ManagerWindow::arrangeWindows(QRect &outLab6, QRect &outObj2, QRect &outObj3) const {
    QRect avail;
    if (screenOverride_.isValid()) {
        avail = screenOverride_;
    } else {
        const QScreen *screen = QGuiApplication::primaryScreen();
        avail = screen ? screen->availableGeometry() : QRect(0, 0, 1440, 820);
        if (avail.width() < 640 || avail.height() < 480) {
            avail = QRect(0, 0, 1440, 820);
        }
    }

    const int margin = 20;
    const int gap = 20;

    if (avail.width() >= 1100) {
        const int usableW = avail.width() - 2 * margin - 2 * gap;
        const int w1 = qBound(380, (usableW * 34) / 100, 500);
        const int w2 = (usableW - w1) / 2;
        const int w3 = usableW - w1 - w2;
        const int h = qBound(440, avail.height() - 2 * margin - 32, 680);
        const int y = avail.y() + margin + 24;

        outLab6 = QRect(avail.x() + margin, y, w1, h);
        outObj2 = QRect(outLab6.right() + 1 + gap, y, w2, h);
        outObj3 = QRect(outObj2.right() + 1 + gap, y, w3, h);
    } else {
        const int usableW = avail.width() - 2 * margin - gap;
        const int usableH = avail.height() - 2 * margin - gap;
        const int wLeft = (usableW * 44) / 100;
        const int wRight = usableW - wLeft;
        const int hHalf = usableH / 2;

        outLab6 = QRect(avail.x() + margin, avail.y() + margin, wLeft, avail.height() - 2 * margin);
        outObj2 = QRect(outLab6.right() + 1 + gap, avail.y() + margin, wRight, hHalf);
        outObj3 = QRect(outLab6.right() + 1 + gap, outObj2.bottom() + 1 + gap,
                        wRight, usableH - hHalf);
    }
}

bool ManagerWindow::RunSession(int n, double minVal, double maxVal) {
    if (sessionInProgress_) {
        appendLog("УВАГА: попередній сеанс ще виконується.");
        return false;
    }
    if (n < 1 || minVal > maxVal) {
        appendLog("ПОМИЛКА: некоректні параметри сеансу (n >= 1, Min <= Max).");
        setStateIndicator("Стан: Помилка параметрів", "#FEF2F2", "#FCA5A5");
        return false;
    }

    sessionInProgress_ = true;
    ++sessionCounter_;

    appendLog(QString("=== Початок сеансу #%1: n = %2, Min = %3, Max = %4 ===")
                  .arg(sessionCounter_)
                  .arg(n)
                  .arg(minVal, 0, 'f', 2)
                  .arg(maxVal, 0, 'f', 2));

    setStateIndicator("Стан: Підготовка процесів Object2 та Object3...", "#FEFCE8", "#FCD34D");
    statusBar()->showMessage("Перевірка та запуск процесів Object2 і Object3...");

    bool obj2Reused = false;
    bool obj3Reused = false;
    if (!ensureProcessRunning(Lab6Ipc::kObject2ServerName, Lab6Ipc::kObject2ExeName, &obj2Reused) ||
        !ensureProcessRunning(Lab6Ipc::kObject3ServerName, Lab6Ipc::kObject3ExeName, &obj3Reused)) {
        setStateIndicator("Стан: Помилка запуску дочірніх програм", "#FEF2F2", "#FCA5A5");
        statusBar()->showMessage("Помилка запуску Object2 або Object3");
        sessionInProgress_ = false;
        return false;
    }

    processInfoLabel_->setText(
        QString("Процеси IPC: Object2 (%1) | Object3 (%2)")
            .arg(obj2Reused ? "перевикористано" : "запущено",
                 obj3Reused ? "перевикористано" : "запущено"));

    // Розміщення вікон трьох програм без перекриття
    QRect rLab6, rObj2, rObj3;
    arrangeWindows(rLab6, rObj2, rObj3);
    lastLab6Rect_ = rLab6;
    lastObj2Rect_ = rObj2;
    lastObj3Rect_ = rObj3;
    setGeometry(rLab6);
    if (!isVisible()) {
        show();
    }
    raise();

    QString reply;
    const QString geomObj2 = QString("GEOMETRY %1 %2 %3 %4")
                                 .arg(rObj2.x())
                                 .arg(rObj2.y())
                                 .arg(rObj2.width())
                                 .arg(rObj2.height());
    appendLog(QString("Lab6 -> Object2: %1").arg(geomObj2));
    if (!sendCommand(Lab6Ipc::kObject2ServerName, geomObj2, &reply)) {
        setStateIndicator("Стан: Помилка розміщення вікна Object2", "#FEF2F2", "#FCA5A5");
        sessionInProgress_ = false;
        return false;
    }
    appendLog(QString("Object2 -> Lab6: %1").arg(reply));

    const QString geomObj3 = QString("GEOMETRY %1 %2 %3 %4")
                                 .arg(rObj3.x())
                                 .arg(rObj3.y())
                                 .arg(rObj3.width())
                                 .arg(rObj3.height());
    appendLog(QString("Lab6 -> Object3: %1").arg(geomObj3));
    if (!sendCommand(Lab6Ipc::kObject3ServerName, geomObj3, &reply)) {
        setStateIndicator("Стан: Помилка розміщення вікна Object3", "#FEF2F2", "#FCA5A5");
        sessionInProgress_ = false;
        return false;
    }
    appendLog(QString("Object3 -> Lab6: %1").arg(reply));

    // Етап 1: команда генерації вектора чисел у Object2
    setStateIndicator("Стан: Очікування генерації та запису в буфер (Object2)...",
                      "#FEFCE8", "#FCD34D");
    statusBar()->showMessage("Надіслано GENERATE до Object2...");

    const QString genCmd = QString("GENERATE %1 %2 %3")
                               .arg(n)
                               .arg(QString::number(minVal, 'f', 6))
                               .arg(QString::number(maxVal, 'f', 6));
    appendLog(QString("Lab6 -> Object2: %1").arg(genCmd));

    if (!sendCommand(Lab6Ipc::kObject2ServerName, genCmd, &reply) ||
        !reply.startsWith(QLatin1String("CLIPBOARD_READY"))) {
        appendLog(QString("ПОМИЛКА від Object2: %1").arg(reply));
        setStateIndicator("Стан: Помилка на етапі Object2", "#FEF2F2", "#FCA5A5");
        sessionInProgress_ = false;
        return false;
    }
    appendLog(QString("Object2 -> Lab6: %1").arg(reply));

    // Етап 2: команда зчитування та сортування буфера обміну в Object3
    setStateIndicator("Стан: Очікування сортування даних із буфера (Object3)...",
                      "#FEFCE8", "#FCD34D");
    statusBar()->showMessage("Надіслано SORT_CLIPBOARD до Object3...");

    const QString sortCmd = QStringLiteral("SORT_CLIPBOARD");
    appendLog(QString("Lab6 -> Object3: %1").arg(sortCmd));

    if (!sendCommand(Lab6Ipc::kObject3ServerName, sortCmd, &reply) ||
        !reply.startsWith(QLatin1String("SORT_DONE"))) {
        appendLog(QString("ПОМИЛКА від Object3: %1").arg(reply));
        setStateIndicator("Стан: Помилка на етапі Object3", "#FEF2F2", "#FCA5A5");
        sessionInProgress_ = false;
        return false;
    }
    appendLog(QString("Object3 -> Lab6: %1").arg(reply));

    appendLog(QString("=== Сеанс #%1 успішно завершено ===").arg(sessionCounter_));
    setStateIndicator(
        QString("Стан: Сеанс #%1 завершено успішно (n = %2, [%3; %4])")
            .arg(sessionCounter_)
            .arg(n)
            .arg(minVal, 0, 'f', 2)
            .arg(maxVal, 0, 'f', 2),
        "#ECFDF5", "#6EE7B7");
    statusBar()->showMessage(
        QString("Сеанс #%1 завершено. Готово до повторного запуску.")
            .arg(sessionCounter_));

    sessionInProgress_ = false;
    return true;
}

void ManagerWindow::closeEvent(QCloseEvent *event) {
    appendLog("Завершення Lab6: надсилання QUIT до Object2 та Object3...");
    sendQuitCommand(Lab6Ipc::kObject2ServerName, "Object2");
    sendQuitCommand(Lab6Ipc::kObject3ServerName, "Object3");
    QMainWindow::closeEvent(event);
}
