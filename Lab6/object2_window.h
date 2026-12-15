#ifndef LAB6_OBJECT2_WINDOW_H
#define LAB6_OBJECT2_WINDOW_H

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
 * @brief Головне вікно незалежної програми Object2 (генератор вектора чисел).
 *
 * Приймає IPC-команди від менеджера Lab6 через QLocalServer:
 * GEOMETRY, GENERATE, PING, QUIT. Записує згенерований вектор у QClipboard.
 */
class Object2Window : public QMainWindow {
    Q_OBJECT

public:
    explicit Object2Window(QWidget *parent = nullptr);
    ~Object2Window() override;

    bool startServer();
    const std::vector<double> &generatedValues() const;
    void setDisplayData(const std::vector<double> &values, double minVal, double maxVal);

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
    bool generateAndPublish(int n, double minVal, double maxVal);
    void populateTable(const std::vector<double> &values);

    QLocalServer *server_ = nullptr;
    QHash<QLocalSocket *, QByteArray> clientBuffers_;
    QLabel *bannerLabel_ = nullptr;
    QLabel *infoLabel_ = nullptr;
    QTableWidget *table_ = nullptr;
    std::vector<double> values_;
    unsigned long long generationSeq_ = 0;
};

#endif // LAB6_OBJECT2_WINDOW_H
