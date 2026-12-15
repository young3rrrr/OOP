#include "mainwindow.h"
#include "my_editor.h"
#include "shape.h"

#include <QAction>
#include <QCursor>
#include <QIcon>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QSize>
#include <QToolBar>
#include <QToolTip>

#include <functional>
#include <vector>

namespace {

struct ShapeToolSpec {
    QString title;
    QString iconPath;
    std::function<Shape *()> factory;
};

} // namespace

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    // Для парного варіанта Ж = 26 об'єкт редактора MyEditor створюється динамічно
    editor = new MyEditor();

    // Початковий заголовок та розміри вікна
    setWindowTitle("Лабораторна робота №4");
    resize(850, 600);

    // Меню «Файл»
    QMenu *fileMenu = menuBar()->addMenu("Файл");
    QAction *actExit = fileMenu->addAction("Вихід");
    connect(actExit, &QAction::triggered, this, &QWidget::close);

    // Меню «Об'єкти» та панель інструментів Toolbar для 6 типів фігур
    objectsMenu = menuBar()->addMenu("Об'єкти");
    toolBar = addToolBar("Панель інструментів");
    toolBar->setMovable(false);
    toolBar->setIconSize(QSize(24, 24));

    const std::vector<ShapeToolSpec> tools = {
        {"Крапка", ":/icons/point.png", []() { return new PointShape(); }},
        {"Лінія", ":/icons/line.png", []() { return new LineShape(); }},
        {"Прямокутник", ":/icons/rect.png", []() { return new RectShape(); }},
        {"Еліпс", ":/icons/ellipse.png", []() { return new EllipseShape(); }},
        {"Лінія з кружечками", ":/icons/line_oo.png", []() { return new LineOOShape(); }},
        {"Каркас куба", ":/icons/cube.png", []() { return new CubeShape(); }},
    };

    for (const ShapeToolSpec &spec : tools) {
        QAction *act = objectsMenu->addAction(QIcon(spec.iconPath), spec.title);
        act->setCheckable(true);
        act->setToolTip(spec.title);
        toolBar->addAction(act);
        shapeActions.push_back(act);

        const auto factory = spec.factory;
        connect(act, &QAction::triggered, this, [this, factory, act]() {
            selectShape(factory(), act);
        });
        connect(act, &QAction::hovered, this, [this, act]() {
            OnNotify(act);
        });
    }

    // Синхронізація позначки активного інструмента перед показом меню
    connect(objectsMenu, &QMenu::aboutToShow, this, [this]() {
        if (editor) {
            editor->OnInitMenuPopup(objectsMenu);
        }
    });

    // Меню «Довідка»
    QMenu *helpMenu = menuBar()->addMenu("Довідка");
    QAction *actAbout = helpMenu->addAction("Про програму");
    connect(actAbout, &QAction::triggered, this, &MainWindow::onAboutTriggered);
}

MainWindow::~MainWindow() {
    // Для парного варіанта Ж = 26 об'єкт редактора MyEditor знищується динамічно у деструкторі
    delete editor;
    editor = nullptr;
}

int MainWindow::canvasTop() const {
    int top = menuBar()->height();
    if (toolBar && toolBar->isVisible()) {
        top += toolBar->height();
    }
    return top;
}

void MainWindow::selectShape(Shape *proto, QAction *activeAction) {
    Q_UNUSED(activeAction);
    if (!editor) {
        delete proto;
        return;
    }

    editor->Start(proto);
    editor->OnInitMenuPopup(objectsMenu);

    const QString shapeName = editor->CurrentShapeName();
    if (!shapeName.isEmpty()) {
        setWindowTitle("Лабораторна робота №4 — " + shapeName);
    } else {
        setWindowTitle("Лабораторна робота №4");
    }
    update();
}

void MainWindow::OnNotify(QAction *action) {
    if (action && toolBar) {
        QToolTip::showText(QCursor::pos(), action->toolTip(), toolBar);
    }
}

void MainWindow::mousePressEvent(QMouseEvent *event) {
    if (editor && event->button() == Qt::LeftButton && event->pos().y() >= canvasTop()) {
        editor->OnLBdown(event->pos().x(), event->pos().y());
        update();
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent *event) {
    if (editor && (event->buttons() & Qt::LeftButton)) {
        editor->OnMouseMove(event->pos().x(), event->pos().y());
        update();
    }
}

void MainWindow::mouseReleaseEvent(QMouseEvent *event) {
    if (editor && event->button() == Qt::LeftButton) {
        editor->OnLBup(event->pos().x(), event->pos().y());
        update();
    }
}

void MainWindow::paintEvent(QPaintEvent *) {
    QPainter painter(this);

    // Заливаємо білим робочу область під меню та панеллю інструментів
    QRect canvasRect = rect();
    canvasRect.setTop(canvasTop());
    painter.fillRect(canvasRect, Qt::white);
    painter.setClipRect(canvasRect);

    if (editor) {
        editor->OnPaint(painter);
    }
}

void MainWindow::onAboutTriggered() {
    QMessageBox::about(
        this,
        "Про програму",
        "Лабораторна робота №4\n"
        "Вдосконалення структури коду графічного редактора об’єктів\n"
        "Варіант: 26");
}
