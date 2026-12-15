#include "object3_window.h"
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
#include <QRegularExpression>
#include <QStatusBar>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>

Object3Window::Object3Window(QWidget *parent) : QMainWindow(parent) {
    setupUi();
}

Object3Window::~Object3Window() {
    if (server_ && server_->isListening()) {
        server_->close();
        QLocalServer::removeServer(Lab6Ipc::kObject3ServerName);
    }
}

void Object3Window::setupUi() {
    setWindowTitle("Object3 — Сортувальник масиву (Варіант 2)");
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
        "Object3: Зчитування з буфера обміну та сортування за зростанням", central);
    bannerLabel_->setWordWrap(true);
    QFont bf = bannerLabel_->font();
    bf.setBold(true);
    bannerLabel_->setFont(bf);
    bannerLabel_->setStyleSheet(
        "QLabel { background-color: #ECFDF5; border: 1px solid #6EE7B7; "
        "border-radius: 5px; padding: 8px 10px; color: #064E3B; }");
    layout->addWidget(bannerLabel_);

    infoLabel_ = new QLabel("Стан: Очікування команди SORT_CLIPBOARD від Lab6...", central);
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

bool Object3Window::startServer() {
    // Перевіряємо, чи не запущений вже живий екземпляр Object3
    QLocalSocket probe;
    probe.connectToServer(Lab6Ipc::kObject3ServerName);
    if (probe.waitForConnected(150)) {
        probe.disconnectFromServer();
        return false;
    }

    QLocalServer::removeServer(Lab6Ipc::kObject3ServerName);
    server_ = new QLocalServer(this);
    connect(server_, &QLocalServer::newConnection, this, &Object3Window::onNewConnection);

    if (!server_->listen(Lab6Ipc::kObject3ServerName)) {
        statusBar()->showMessage(
            QString("Помилка запуску сервера: %1").arg(server_->errorString()));
        return false;
    }

    statusBar()->showMessage(
        QString("Сервер IPC активний: %1").arg(Lab6Ipc::kObject3ServerName));
    return true;
}

const std::vector<double> &Object3Window::sortedValues() const {
    return values_;
}

void Object3Window::onNewConnection() {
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

void Object3Window::onClientReadyRead(QLocalSocket *client) {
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

void Object3Window::onClientDisconnected(QLocalSocket *client) {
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

void Object3Window::sendReply(QLocalSocket *client, const QString &reply) {
    if (!client || client->state() != QLocalSocket::ConnectedState) {
        return;
    }
    client->write((reply + "\n").toUtf8());
    client->flush();
}

void Object3Window::processCommand(QLocalSocket *client, const QString &commandLine) {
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

    if (cmd == QLatin1String("SORT_CLIPBOARD")) {
        int count = 0;
        if (sortFromClipboard(&count)) {
            sendReply(client, QString("SORT_DONE %1").arg(count));
        } else {
            sendReply(client, QStringLiteral("ERROR Буфер обміну порожній або містить нечислові дані"));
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

bool Object3Window::sortFromClipboard(int *outCount) {
    QString text = QApplication::clipboard()->text();
    if (QGuiApplication::platformName() == QLatin1String("offscreen") &&
        text.trimmed().isEmpty()) {
        QFile bridge(Lab6Ipc::OffscreenClipboardBridgePath());
        if (bridge.open(QIODevice::ReadOnly | QIODevice::Text)) {
            text = QString::fromUtf8(bridge.readAll());
            bridge.close();
        }
    }

    const QStringList tokens =
        text.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
    if (tokens.isEmpty()) {
        infoLabel_->setText("Помилка: буфер обміну порожній.");
        statusBar()->showMessage("Помилка зчитування буфера обміну");
        return false;
    }

    std::vector<double> parsed;
    parsed.reserve(static_cast<size_t>(tokens.size()));
    for (const QString &tok : tokens) {
        bool ok = false;
        const double val = tok.toDouble(&ok);
        if (!ok) {
            infoLabel_->setText(QString("Помилка розбору числа: \"%1\"").arg(tok));
            statusBar()->showMessage("Помилка формату числових даних");
            return false;
        }
        parsed.push_back(val);
    }

    std::sort(parsed.begin(), parsed.end());
    values_ = std::move(parsed);

    populateTable(values_);

    const int n = static_cast<int>(values_.size());
    if (outCount) {
        *outCount = n;
    }

    const QString msg = QString("Відсортовано: %1 | Мін: %2 | Макс: %3")
                            .arg(n)
                            .arg(values_.front(), 0, 'f', 2)
                            .arg(values_.back(), 0, 'f', 2);
    infoLabel_->setText(msg);
    statusBar()->showMessage(msg);
    return true;
}

void Object3Window::populateTable(const std::vector<double> &values) {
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

void Object3Window::closeEvent(QCloseEvent *event) {
    if (server_ && server_->isListening()) {
        server_->close();
        QLocalServer::removeServer(Lab6Ipc::kObject3ServerName);
    }
    QMainWindow::closeEvent(event);
}
