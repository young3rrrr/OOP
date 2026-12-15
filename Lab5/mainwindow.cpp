#include "mainwindow.h"
#include "my_editor.h"
#include "my_table.h"
#include "shape.h"

#include <QAction>
#include <QActionGroup>
#include <QCloseEvent>
#include <QCursor>
#include <QFileDialog>
#include <QIcon>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QRect>
#include <QSignalBlocker>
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

QString EnsureCsvExtension(const QString &path) {
    if (path.isEmpty() || path.endsWith(".csv", Qt::CaseInsensitive)) {
        return path;
    }
    return path + ".csv";
}

} // namespace

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Лабораторна робота №5");
    resize(900, 620);

    // --- Меню «Файл» ---
    QMenu *fileMenu = menuBar()->addMenu("Файл");
    QAction *actOpenCsv = fileMenu->addAction("Відкрити з CSV...");
    QAction *actSaveCsv = fileMenu->addAction("Зберегти у CSV...");
    fileMenu->addSeparator();
    QAction *actClearAll = fileMenu->addAction("Очистити все");
    fileMenu->addSeparator();
    QAction *actExit = fileMenu->addAction("Вихід");

    connect(actOpenCsv, &QAction::triggered, this, &MainWindow::onOpenCsvTriggered);
    connect(actSaveCsv, &QAction::triggered, this, &MainWindow::onSaveCsvTriggered);
    connect(actClearAll, &QAction::triggered, this, &MainWindow::onClearAllTriggered);
    connect(actExit, &QAction::triggered, this, &QWidget::close);

    // --- Меню «Об’єкти» та панель інструментів Toolbar ---
    objectsMenu = menuBar()->addMenu("Об’єкти");
    toolBar = addToolBar("Панель інструментів");
    toolBar->setMovable(false);
    toolBar->setIconSize(QSize(24, 24));

    auto *toolGroup = new QActionGroup(this);
    toolGroup->setExclusive(true);

    const std::vector<ShapeToolSpec> tools = {
        {"Точка", ":/icons/point.png", []() { return new PointShape(); }},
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
        toolGroup->addAction(act);
        toolBar->addAction(act);
        shapeActions.push_back(act);

        const auto factory = spec.factory;
        const QString title = spec.title;
        connect(act, &QAction::triggered, this, [this, factory, title]() {
            MyEditor::getInstance()->Start(factory());
            setWindowTitle("Лабораторна робота №5 — " + title);
        });
        connect(act, &QAction::hovered, this, [this, act]() {
            OnNotify(act);
        });
    }

    // --- Меню «Таблиця» ---
    QMenu *tableMenu = menuBar()->addMenu("Таблиця");
    tableToggleAction = tableMenu->addAction("Вікно таблиці об’єктів");
    tableToggleAction->setCheckable(true);
    connect(tableToggleAction, &QAction::toggled, this, &MainWindow::onTableToggled);

    // --- Меню «Довідка» ---
    QMenu *helpMenu = menuBar()->addMenu("Довідка");
    QAction *actAbout = helpMenu->addAction("Про програму");
    connect(actAbout, &QAction::triggered, this, &MainWindow::onAboutTriggered);

    // --- Немодальне вікно таблиці об'єктів та зворотні виклики ---
    tableDialog = new MyTable(this);
    tableDialog->SetRowSelectedCallback([this](int row) {
        MyEditor::getInstance()->SetSelectedIndex(row);
        update();
    });
    tableDialog->SetRowDeleteCallback([this](int row) {
        MyEditor::getInstance()->RemoveAt(row);
    });
    tableDialog->SetClosedCallback([this]() {
        if (tableToggleAction) {
            const QSignalBlocker blocker(tableToggleAction);
            tableToggleAction->setChecked(false);
        }
    });

    MyEditor::getInstance()->SetOnChangedCallback([this]() {
        syncTableAndCanvas();
    });
}

MainWindow::~MainWindow() {
    MyEditor::getInstance()->SetOnChangedCallback(nullptr);
    MyEditor::destroyInstance();
}

int MainWindow::canvasTop() const {
    int top = menuBar()->height();
    if (toolBar && toolBar->isVisible()) {
        top += toolBar->height();
    }
    return top;
}

void MainWindow::syncTableAndCanvas() {
    MyEditor *editor = MyEditor::getInstance();
    if (tableDialog) {
        tableDialog->ClearTable();
        for (int i = 0; i < editor->ShapeCount(); ++i) {
            const Shape *s = editor->ShapeAt(i);
            if (s) {
                tableDialog->AddObjectRow(s->Name(), s->X1(), s->Y1(), s->X2(), s->Y2());
            }
        }
        if (editor->SelectedIndex() >= 0) {
            tableDialog->SelectRow(editor->SelectedIndex());
        }
    }
    update();
}

void MainWindow::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && event->pos().y() >= canvasTop()) {
        MyEditor::getInstance()->OnLBdown(event->pos().x(), event->pos().y());
        update();
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent *event) {
    if (event->buttons() & Qt::LeftButton) {
        MyEditor::getInstance()->OnMouseMove(event->pos().x(), event->pos().y());
        update();
    }
}

void MainWindow::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        MyEditor::getInstance()->OnLBup(event->pos().x(), event->pos().y());
        update();
    }
}

void MainWindow::paintEvent(QPaintEvent *) {
    QPainter painter(this);

    QRect canvasRect = rect();
    canvasRect.setTop(canvasTop());
    painter.fillRect(canvasRect, Qt::white);
    painter.setClipRect(canvasRect);

    MyEditor::getInstance()->OnPaint(painter);
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (tableDialog && tableDialog->isVisible()) {
        tableDialog->close();
    }
    QMainWindow::closeEvent(event);
}

void MainWindow::onOpenCsvTriggered() {
    const QString path = QFileDialog::getOpenFileName(
        this,
        "Відкрити таблицю об’єктів з CSV",
        QString(),
        "CSV файли (*.csv);;Усі файли (*)");
    if (path.isEmpty()) {
        return;
    }
    if (!LoadObjectsFromCsv(path)) {
        QMessageBox::warning(this, "Помилка відкриття CSV",
                             "Не вдалося завантажити об’єкти з вибраного CSV-файлу.");
    }
}

void MainWindow::onSaveCsvTriggered() {
    const QString rawPath = QFileDialog::getSaveFileName(
        this,
        "Зберегти таблицю об’єктів у CSV",
        "objects.csv",
        "CSV файли (*.csv);;Усі файли (*)");
    if (rawPath.isEmpty()) {
        return;
    }
    const QString path = EnsureCsvExtension(rawPath);
    if (!SaveObjectsToCsv(path)) {
        QMessageBox::warning(this, "Помилка збереження CSV",
                             "Не вдалося записати об’єкти у вибраний CSV-файл.");
    }
}

void MainWindow::onClearAllTriggered() {
    MyEditor::getInstance()->ClearAll();
}

void MainWindow::onTableToggled(bool checked) {
    if (!tableDialog) {
        return;
    }
    if (checked) {
        tableDialog->show();
        tableDialog->raise();
        tableDialog->activateWindow();
    } else {
        tableDialog->hide();
    }
}

void MainWindow::onAboutTriggered() {
    QMessageBox::about(
        this,
        "Про програму",
        "Лабораторна робота №5\n"
        "Розробка багатовіконного інтерфейсу користувача для графічного редактора об’єктів\n\n"
        "Виконав: Рубан Олексій Андрійович (група ІМ-54)\n"
        "Номер у списку (варіант): Ж = 26 (класичний Singleton)");
}

void MainWindow::OnNotify(QAction *action) {
    if (action && toolBar) {
        QToolTip::showText(QCursor::pos(), action->toolTip(), toolBar);
    }
}

bool MainWindow::LoadObjectsFromCsv(const QString &filePath) {
    return MyEditor::getInstance()->LoadFromCsv(filePath);
}

bool MainWindow::SaveObjectsToCsv(const QString &filePath) const {
    return MyEditor::getInstance()->SaveToCsv(filePath);
}

MyTable *MainWindow::TableWindow() const {
    return tableDialog;
}

QToolBar *MainWindow::ToolBarWidget() const {
    return toolBar;
}

QAction *MainWindow::ActionForShape(const QString &shapeName) const {
    for (QAction *act : shapeActions) {
        if (act && act->text() == shapeName) {
            return act;
        }
    }
    return nullptr;
}

QAction *MainWindow::TableToggleAction() const {
    return tableToggleAction;
}
