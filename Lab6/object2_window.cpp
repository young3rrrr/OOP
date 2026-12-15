#include "object2_window.h"
#include "ipc_common.h"

#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QFile>
#include <QFont>
#include <QGuiApplication>
#include <QHeaderView>
#include <QLabel>
#include <QLocalServer>
#include <QLocalSocket>
#include <QStatusBar>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <chrono>
#include <random>

Object2Window::Object2Window(QWidget *parent) : QMainWindow(parent) {
    setupUi();
}

Object2Window::~Object2Window() {
    if (server_ && server_->isListening()) {
        server_->close();
        QLocalServer::removeServer(Lab6Ipc::kObject2ServerName);
    }
}

void Object2Window::setupUi() {
    setWindowTitle("Object2 — Генератор вектора (Варіант 2)");
    setMinimumSize(340, 420);
    resize(460, 560);
    setStyleSheet(
        "QMainWindow { background-color: #FFFFFF; color: #0F172A; }"
        "QStatusBar { background-color: #F1F5F9; color: #334155; border-top: 1px solid #CBD5E1; }");

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(12, 10, 12, 10);
    layout->setSpacing(8);

    bannerLabel_ = new QLabel(
        "Object2: Генерація вектора з n дробових чисел (double)", central);
    bannerLabel_->setWordWrap(true);
    QFont bf = bannerLabel_->font();
    bf.setBold(true);
    bannerLabel_->setFont(bf);
    bannerLabel_->setStyleSheet(
        "QLabel { background-color: #EEF2FF; border: 1px solid #A5B4FC; "
        "border-radius: 5px; padding: 8px 10px; color: #1E1B4B; }");
    layout->addWidget(bannerLabel_);

    infoLabel_ = new QLabel("Стан: Очікування команди GENERATE від Lab6...", central);
    infoLabel_->setWordWrap(true);
    infoLabel_->setStyleSheet("color: #334155; padding: 2px 4px;");
    layout->addWidget(infoLabel_);

    table_ = new QTableWidget(0, 4, central);
    table_->setHorizontalHeaderLabels(
        {"Стовпець 1", "Стовпець 2", "Стовпець 3", "Стовпець 4"});
    table_->horizontalHeader()->setMinimumSectionSize(60);
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table_->verticalHeader()->setVisible(false);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setAlternatingRowColors(true);
    QFont tableFont("DejaVu Sans Mono", 9);
    tableFont.setStyleHint(QFont::Monospace);
    table_->setFont(tableFont);
    table_->setStyleSheet(
        "QTableWidget { border: 1px solid #CBD5E1; gridline-color: #E2E8F0; "
        "background-color: #FFFFFF; alternate-background-color: #F8FAFC; color: #0F172A; }"
        "QTableWidget::item { color: #0F172A; padding: 2px 4px; }"
        "QHeaderView::section { background-color: #E2E8F0; color: #0F172A; "
        "font-size: 11px; font-weight: bold; padding: 4px 2px; border: 1px solid #CBD5E1; }");
    layout->addWidget(table_, 1);

    setCentralWidget(central);
    statusBar()->setSizeGripEnabled(false);
    statusBar()->showMessage("Сервер IPC: підготовка...");
}

bool Object2Window::startServer() {
    // Перевіряємо, чи не запущений вже живий екземпляр Object2
    QLocalSocket probe;
    probe.connectToServer(Lab6Ipc::kObject2ServerName);
    if (probe.waitForConnected(150)) {
        probe.disconnectFromServer();
        return false;
    }

    QLocalServer::removeServer(Lab6Ipc::kObject2ServerName);
    server_ = new QLocalServer(this);
    connect(server_, &QLocalServer::newConnection, this, &Object2Window::onNewConnection);

    if (!server_->listen(Lab6Ipc::kObject2ServerName)) {
        statusBar()->showMessage(
            QString("Помилка запуску сервера: %1").arg(server_->errorString()));
        return false;
    }

    statusBar()->showMessage(
        QString("Сервер IPC активний: %1").arg(Lab6Ipc::kObject2ServerName));
    return true;
}

const std::vector<double> &Object2Window::generatedValues() const {
    return values_;
}

void Object2Window::setDisplayData(const std::vector<double> &values,
                                   double minVal, double maxVal) {
    values_ = values;
    populateTable(values_);
    const QString msg = QString("Згенеровано: %1 | Діапазон: [%2; %3] | У буфері обміну")
                            .arg(static_cast<int>(values_.size()))
                            .arg(minVal, 0, 'f', 2)
                            .arg(maxVal, 0, 'f', 2);
    infoLabel_->setText(msg);
    statusBar()->showMessage(QString("Згенеровано: %1 | [%2; %3] | У буфері")
                                 .arg(static_cast<int>(values_.size()))
                                 .arg(minVal, 0, 'f', 2)
                                 .arg(maxVal, 0, 'f', 2));
}

void Object2Window::onNewConnection() {
    while (server_ && server_->hasPendingConnections()) {
        QLocalSocket *client = server_->nextPendingConnection();
        if (!client) {
            continue;
        }
        clientBuffers_.insert(client, QByteArray());
        connect(client, &QLocalSocket::readyRead, this,
                [this, client]() { onClientReadyRead(client); });
        connect(client, &QLocalSocket::disconnected, this,
                [this, client]() { onClientDisconnected(client); });
    }
}

void Object2Window::onClientReadyRead(QLocalSocket *client) {
    if (!client) {
        return;
    }
    QByteArray &buf = clientBuffers_[client];
    buf.append(client->readAll());

    int nlIdx = -1;
    while ((nlIdx = buf.indexOf('\n')) >= 0) {
        const QString line = QString::fromUtf8(buf.left(nlIdx)).trimmed();
        buf.remove(0, nlIdx + 1);
        if (!line.isEmpty()) {
            processCommand(client, line);
        }
    }
}

void Object2Window::onClientDisconnected(QLocalSocket *client) {
    if (!client) {
        return;
    }
    QByteArray buf = clientBuffers_.take(client);
    buf.append(client->readAll());
    const QString remainder = QString::fromUtf8(buf).trimmed();
    if (!remainder.isEmpty()) {
        processCommand(client, remainder);
    }
    client->deleteLater();
}

void Object2Window::sendReply(QLocalSocket *client, const QString &reply) {
    if (!client || client->state() != QLocalSocket::ConnectedState) {
        return;
    }
    client->write((reply + "\n").toUtf8());
    client->flush();
}

void Object2Window::processCommand(QLocalSocket *client, const QString &commandLine) {
    const QStringList parts = commandLine.split(' ', Qt::SkipEmptyParts);
    if (parts.isEmpty()) {
        return;
    }

    const QString &cmd = parts.at(0);
    if (cmd == QLatin1String("PING")) {
        sendReply(client, QStringLiteral("PONG"));
        return;
    }

    if (cmd == QLatin1String("PID")) {
        sendReply(client, QString("PID %1").arg(QCoreApplication::applicationPid()));
        return;
    }

    if (cmd == QLatin1String("VALUES")) {
        QStringList items;
        items.reserve(static_cast<int>(values_.size()));
        for (double v : values_) {
            items.append(QString::number(v, 'f', 6));
        }
        sendReply(client, QString("VALUES %1").arg(items.join(' ')));
        return;
    }

    if (cmd == QLatin1String("GEOMETRY") && parts.size() == 5) {
        bool okX = false, okY = false, okW = false, okH = false;
        const int x = parts.at(1).toInt(&okX);
        const int y = parts.at(2).toInt(&okY);
        const int w = parts.at(3).toInt(&okW);
        const int h = parts.at(4).toInt(&okH);
        if (okX && okY && okW && okH && w > 100 && h > 100) {
            if (isMinimized()) {
                showNormal();
            }
            setGeometry(x, y, w, h);
            show();
            raise();
            sendReply(client, QStringLiteral("GEOMETRY_OK"));
        } else {
            sendReply(client, QStringLiteral("ERROR Некоректні параметри GEOMETRY"));
        }
        return;
    }

    if (cmd == QLatin1String("GENERATE") && parts.size() == 4) {
        bool okN = false, okMin = false, okMax = false;
        const int n = parts.at(1).toInt(&okN);
        const double minVal = parts.at(2).toDouble(&okMin);
        const double maxVal = parts.at(3).toDouble(&okMax);
        if (!okN || !okMin || !okMax || n < 1 || minVal > maxVal) {
            sendReply(client, QStringLiteral("ERROR Некоректні параметри GENERATE"));
            return;
        }
        if (generateAndPublish(n, minVal, maxVal)) {
            sendReply(client, QString("CLIPBOARD_READY %1").arg(n));
        } else {
            sendReply(client, QStringLiteral("ERROR Не вдалося записати дані в буфер обміну"));
        }
        return;
    }

    if (cmd == QLatin1String("QUIT")) {
        sendReply(client, QStringLiteral("QUIT_OK"));
        QTimer::singleShot(25, this, [this]() {
            close();
            qApp->quit();
        });
        return;
    }

    sendReply(client, QString("ERROR Невідома команда: %1").arg(cmd));
}

bool Object2Window::generateAndPublish(int n, double minVal, double maxVal) {
    ++generationSeq_;
    std::random_device rd;
    const auto nowTicks = static_cast<unsigned long long>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count());
    std::seed_seq seed{
        rd(),
        static_cast<unsigned int>(nowTicks & 0xffffffffULL),
        static_cast<unsigned int>((nowTicks >> 32) & 0xffffffffULL),
        static_cast<unsigned int>(generationSeq_)};
    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> dist(minVal, maxVal);

    values_.resize(static_cast<size_t>(n));
    for (int i = 0; i < n; ++i) {
        values_[static_cast<size_t>(i)] = dist(rng);
    }

    populateTable(values_);

    // Формування текстового представлення з точністю 6 знаків після коми
    QStringList lines;
    QStringList rowTokens;
    for (int i = 0; i < n; ++i) {
        rowTokens.append(QString::number(values_[static_cast<size_t>(i)], 'f', 6));
        if (rowTokens.size() == 4 || i == n - 1) {
            lines.append(rowTokens.join(' '));
            rowTokens.clear();
        }
    }
    const QString clipboardText = lines.join('\n');

    QApplication::clipboard()->setText(clipboardText);
    if (QGuiApplication::platformName() == QLatin1String("offscreen")) {
        QFile bridge(Lab6Ipc::OffscreenClipboardBridgePath());
        if (!bridge.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
            return false;
        }
        bridge.write(clipboardText.toUtf8());
        bridge.close();
    }

    const QString msg = QString("Згенеровано: %1 | Діапазон: [%2; %3] | У буфері обміну")
                            .arg(n)
                            .arg(minVal, 0, 'f', 2)
                            .arg(maxVal, 0, 'f', 2);
    infoLabel_->setText(msg);
    statusBar()->showMessage(QString("Згенеровано: %1 | [%2; %3] | У буфері")
                                 .arg(n)
                                 .arg(minVal, 0, 'f', 2)
                                 .arg(maxVal, 0, 'f', 2));
    return true;
}

void Object2Window::populateTable(const std::vector<double> &values) {
    const int n = static_cast<int>(values.size());
    const int cols = 4;
    const int rows = (n + cols - 1) / cols;

    table_->clearContents();
    table_->setRowCount(rows);
    table_->setColumnCount(cols);

    for (int i = 0; i < n; ++i) {
        const int r = i / cols;
        const int c = i % cols;
        auto *item = new QTableWidgetItem(
            QString("[%1]: %2").arg(i).arg(values[static_cast<size_t>(i)], 0, 'f', 2));
        item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        table_->setItem(r, c, item);
    }
}

void Object2Window::closeEvent(QCloseEvent *event) {
    if (server_ && server_->isListening()) {
        server_->close();
        QLocalServer::removeServer(Lab6Ipc::kObject2ServerName);
    }
    QMainWindow::closeEvent(event);
}
