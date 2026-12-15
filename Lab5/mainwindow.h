#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>
#include <vector>

class MyTable;
class QAction;
class QCloseEvent;
class QMenu;
class QMouseEvent;
class QPaintEvent;
class QToolBar;

// Головне вікно графічного редактора об'єктів для Лабораторної роботи №5
class MainWindow : public QMainWindow {
    Q_OBJECT

private:
    QMenu *objectsMenu = nullptr;
    QToolBar *toolBar = nullptr;
    MyTable *tableDialog = nullptr;
    QAction *tableToggleAction = nullptr;
    std::vector<QAction *> shapeActions;

    int canvasTop() const;
    void syncTableAndCanvas();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onOpenCsvTriggered();
    void onSaveCsvTriggered();
    void onClearAllTriggered();
    void onTableToggled(bool checked);
    void onAboutTriggered();
    void OnNotify(QAction *action);

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    // Публічні допоміжні методи для програмного відкриття/збереження та інспектування в тестах
    bool LoadObjectsFromCsv(const QString &filePath);
    bool SaveObjectsToCsv(const QString &filePath) const;

    MyTable *TableWindow() const;
    QToolBar *ToolBarWidget() const;
    QAction *ActionForShape(const QString &shapeName) const;
    QAction *TableToggleAction() const;
};

#endif // MAINWINDOW_H
