#ifndef LAB6_OBJECT3_WINDOW_H
#define LAB6_OBJECT3_WINDOW_H

#include <QByteArray>
#include <QHash>
#include <QMainWindow>
#include <QString>

#include <vector>

class QCloseEvent;
class QLabel;
class QLocalServer;
class QLocalSocket;
class QTableWidget;

/**
 * @brief Головне вікно незалежної програми Object3 (сортувальник чисел).
 *
 * Приймає IPC-команди від менеджера Lab6 через QLocalServer:
 * GEOMETRY, SORT_CLIPBOARD, PING, QUIT. Зчитує масив із QClipboard і сортує його.
 */
class Object3Window : public QMainWindow {
    Q_OBJECT

public:
    explicit Object3Window(QWidget *parent = nullptr);
    ~Object3Window() override;

    bool startServer();
    bool sortFromClipboard(int *outCount = nullptr);
    const std::vector<double> &sortedValues() const;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onNewConnection();
    void onClientReadyRead(QLocalSocket *client);
    void onClientDisconnected(QLocalSocket *client);

private:
    void setupUi();
    void processCommand(QLocalSocket *client, const QString &commandLine);
    void sendReply(QLocalSocket *client, const QString &reply);
    void populateTable(const std::vector<double> &values);

    QLocalServer *server_ = nullptr;
    QHash<QLocalSocket *, QByteArray> clientBuffers_;
    QLabel *bannerLabel_ = nullptr;
    QLabel *infoLabel_ = nullptr;
    QTableWidget *table_ = nullptr;
    std::vector<double> values_;
};

#endif // LAB6_OBJECT3_WINDOW_H
