#ifndef MY_TABLE_H
#define MY_TABLE_H

#include <QDialog>
#include <QString>
#include <functional>

class QCloseEvent;
class QPushButton;
class QTableWidget;

// Немодальне вікно таблиці графічних об'єктів.
// Модуль є повністю незалежним: не підключає жодних інших файлів проєкту
// і взаємодіє з клієнтом виключно через функції зворотного виклику (Callback).
class MyTable : public QDialog {
    Q_OBJECT

private:
    QTableWidget *tableWidget = nullptr;
    QPushButton *deleteButton = nullptr;

    std::function<void(int)> rowSelectedCallback;
    std::function<void(int)> rowDeleteCallback;
    std::function<void()> closedCallback;

private slots:
    void onSelectionChanged();
    void onDeleteTriggered();

protected:
    void closeEvent(QCloseEvent *event) override;

public:
    explicit MyTable(QWidget *parent = nullptr);
    ~MyTable() override = default;

    // Реєстрація зворотних викликів клієнта
    void SetRowSelectedCallback(std::function<void(int)> cb);
    void SetRowDeleteCallback(std::function<void(int)> cb);
    void SetClosedCallback(std::function<void()> cb);

    // Методи керування вмістом і виділенням таблиці
    void ClearTable();
    void AddObjectRow(const QString &name, long x1, long y1, long x2, long y2);
    void SelectRow(int index);

    int RowCount() const;
    int SelectedRow() const;
};

#endif // MY_TABLE_H
