#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>
#include <vector>

class MyEditor;
class QAction;
class QMenu;
class QMouseEvent;
class QPaintEvent;
class QToolBar;
class Shape;

// Головне вікно графічного редактора для Лабораторної роботи №4
class MainWindow : public QMainWindow {
    Q_OBJECT

private:
    MyEditor *editor = nullptr;
    QMenu *objectsMenu = nullptr;
    QToolBar *toolBar = nullptr;
    std::vector<QAction *> shapeActions;

    int canvasTop() const;
    void selectShape(Shape *proto, QAction *activeAction);

protected:
    // Обробка подій миші та перемалювання робочого полотна
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private slots:
    void OnNotify(QAction *action);
    void onAboutTriggered();

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
};

#endif // MAINWINDOW_H
