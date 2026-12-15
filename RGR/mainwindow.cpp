#include "mainwindow.h"
#include "viewer.h"

#include <QAction>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QWidget>

namespace {

// Форматує цілочисельне значення корекції зі знаком '+' для додатних чисел
QString FormatSignedValue(int value) {
    if (value > 0) {
        return QString("+%1").arg(value);
    }
    return QString::number(value);
}

// Додає до сітки рядок керування параметром: підпис, слайдер, числовий індикатор та кнопку "0"
void AddSliderControlRow(
    QGridLayout *grid,
    int row,
    const QString &title,
    int minValue,
    int maxValue,
    QWidget *parent,
    QSlider *&outSlider,
    QLabel *&outValueLabel,
    MainWindow *window,
    void (MainWindow::*slotMethod)()) {
    QLabel *titleLabel = new QLabel(title, parent);

    outSlider = new QSlider(Qt::Horizontal, parent);
    outSlider->setRange(minValue, maxValue);
    outSlider->setValue(0);
    outSlider->setTracking(true);

    outValueLabel = new QLabel("0", parent);
    outValueLabel->setMinimumWidth(44);
    outValueLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

    QPushButton *zeroButton = new QPushButton("0", parent);
    zeroButton->setFixedWidth(32);
    zeroButton->setToolTip("Скинути цей параметр до 0");

    grid->addWidget(titleLabel, row, 0);
    grid->addWidget(outSlider, row, 1);
    grid->addWidget(outValueLabel, row, 2);
    grid->addWidget(zeroButton, row, 3);

    QObject::connect(outSlider, &QSlider::valueChanged, window, slotMethod);
    QObject::connect(zeroButton, &QPushButton::clicked, outSlider, [outSlider]() {
        outSlider->setValue(0);
    });
}

} // namespace

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("РГР — Обробка растрових зображень (Варіант 5)");
    resize(850, 600);

    // Створення панелі інструментів строго під головним меню
    toolBar = new ImageToolBar(this);
    addToolBar(Qt::TopToolBarArea, toolBar);
    toolBar->SetEditingEnabled(false);

    SetupMenus();
    SetupControlPanel();

    viewer = new ImageViewer(this);

    QWidget *central = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addWidget(controlPanel);
    mainLayout->addWidget(viewer, 1);
    setCentralWidget(central);

    connect(toolBar, &ImageToolBar::modeChanged, this, &MainWindow::OnModeChanged);
    connect(toolBar, &ImageToolBar::resetRequested, this, &MainWindow::OnResetRequested);

    UpdateStatusBar();
}

QString MainWindow::EnsureBmpExtension(const QString &filePath) {
    if (filePath.trimmed().isEmpty()) {
        return filePath;
    }
    if (!filePath.endsWith(".bmp", Qt::CaseInsensitive)) {
        return filePath + ".bmp";
    }
    return filePath;
}

bool MainWindow::LoadBmpFromPath(const QString &filePath, QString *errorOut) {
    BmpImage loadedImage;
    QString err;
    if (!BmpFile::Load24BitBmp(filePath, loadedImage, err)) {
        if (errorOut) {
            *errorOut = err;
        }
        return false;
    }

    currentFilePath = filePath;
    processor.SetOriginal(loadedImage);
    SyncControlsFromSettings();

    viewer->SetImage(processor.CurrentImage());
    toolBar->SetEditingEnabled(true);
    saveAction->setEnabled(true);
    saveAsAction->setEnabled(true);

    UpdateStatusBar();
    if (errorOut) {
        errorOut->clear();
    }
    return true;
}

bool MainWindow::SaveBmpToPath(const QString &filePath, QString *errorOut) {
    if (!processor.HasImage()) {
        if (errorOut) {
            *errorOut = "Немає завантаженого зображення для збереження.";
        }
        return false;
    }

    QString err;
    if (!BmpFile::Save24BitBmp(filePath, processor.CurrentImage(), err)) {
        if (errorOut) {
            *errorOut = err;
        }
        return false;
    }

    currentFilePath = filePath;
    UpdateStatusBar();
    if (errorOut) {
        errorOut->clear();
    }
    return true;
}

void MainWindow::SetFilterSettings(const FilterSettings &settings) {
    processor.ApplySettings(settings);
    SyncControlsFromSettings();

    if (processor.HasImage()) {
        viewer->SetImage(processor.CurrentImage());
    }
    UpdateStatusBar();
}

FilterSettings MainWindow::CurrentFilterSettings() const {
    return processor.Settings();
}

ImageToolBar *MainWindow::ToolBarWidget() const {
    return toolBar;
}

ImageViewer *MainWindow::ViewerWidget() const {
    return viewer;
}

QString MainWindow::CurrentFilePath() const {
    return currentFilePath;
}

void MainWindow::OnOpenTriggered() {
    const QString initialDir = currentFilePath.isEmpty()
                                   ? QString()
                                   : QFileInfo(currentFilePath).absolutePath();
    const QString selectedPath = QFileDialog::getOpenFileName(
        this,
        "Відкрити BMP зображення",
        initialDir,
        "Зображення BMP 24-біт (*.bmp *.BMP);;Усі файли (*)");
    if (selectedPath.isEmpty()) {
        return;
    }

    QString errorMessage;
    if (!LoadBmpFromPath(selectedPath, &errorMessage)) {
        QMessageBox::warning(this, "Помилка відкриття файлу", errorMessage);
    }
}

void MainWindow::OnSaveTriggered() {
    if (!processor.HasImage()) {
        return;
    }
    if (currentFilePath.isEmpty()) {
        OnSaveAsTriggered();
        return;
    }

    QString errorMessage;
    if (!SaveBmpToPath(currentFilePath, &errorMessage)) {
        QMessageBox::warning(this, "Помилка збереження файлу", errorMessage);
    }
}

void MainWindow::OnSaveAsTriggered() {
    if (!processor.HasImage()) {
        return;
    }

    const QString selectedPath = QFileDialog::getSaveFileName(
        this,
        "Записати BMP зображення як",
        currentFilePath,
        "Зображення BMP 24-біт (*.bmp)");
    if (selectedPath.isEmpty()) {
        return;
    }

    const QString targetPath = EnsureBmpExtension(selectedPath);
    QString errorMessage;
    if (!SaveBmpToPath(targetPath, &errorMessage)) {
        QMessageBox::warning(this, "Помилка збереження файлу", errorMessage);
    }
}

void MainWindow::OnAboutTriggered() {
    QMessageBox::about(
        this,
        "Про програму",
        "Розрахунково-графічна робота (РГР)\n"
        "Обробка растрових зображень формату BMP (24 біти)\n"
        "Варіант 5\n\n");
}

void MainWindow::OnModeChanged(EditMode mode) {
    if (mode == EditMode::None) {
        controlPanel->setVisible(false);
        return;
    }

    int targetIndex = 0;
    switch (mode) {
    case EditMode::Brightness:
        targetIndex = 0;
        break;
    case EditMode::Contrast:
        targetIndex = 1;
        break;
    case EditMode::Rgb:
        targetIndex = 2;
        break;
    case EditMode::None:
        return;
    }

    controlStack->setCurrentIndex(targetIndex);
    for (int i = 0; i < controlStack->count(); ++i) {
        QWidget *page = controlStack->widget(i);
        const QSizePolicy::Policy vPolicy =
            (i == targetIndex) ? QSizePolicy::Preferred : QSizePolicy::Ignored;
        page->setSizePolicy(QSizePolicy::Preferred, vPolicy);
    }
    controlStack->updateGeometry();
    controlPanel->setVisible(true);
}

void MainWindow::OnResetRequested() {
    processor.Reset();
    SyncControlsFromSettings();

    if (processor.HasImage()) {
        viewer->SetImage(processor.CurrentImage());
    }
    UpdateStatusBar();
}

void MainWindow::OnSlidersChanged() {
    FilterSettings updated;
    updated.brightness = brightnessSlider->value();
    updated.contrast = contrastSlider->value();
    updated.deltaR = redSlider->value();
    updated.deltaG = greenSlider->value();
    updated.deltaB = blueSlider->value();

    SetFilterSettings(updated);
}

void MainWindow::SetupMenus() {
    QMenu *fileMenu = menuBar()->addMenu("Файл");
    openAction = fileMenu->addAction("Відкрити...");
    openAction->setShortcut(QKeySequence::Open);

    saveAction = fileMenu->addAction("Записати");
    saveAction->setShortcut(QKeySequence::Save);
    saveAction->setEnabled(false);

    saveAsAction = fileMenu->addAction("Записати як...");
    saveAsAction->setShortcut(QKeySequence::SaveAs);
    saveAsAction->setEnabled(false);

    fileMenu->addSeparator();
    exitAction = fileMenu->addAction("Вихід");
    exitAction->setShortcut(QKeySequence::Quit);

    connect(openAction, &QAction::triggered, this, &MainWindow::OnOpenTriggered);
    connect(saveAction, &QAction::triggered, this, &MainWindow::OnSaveTriggered);
    connect(saveAsAction, &QAction::triggered, this, &MainWindow::OnSaveAsTriggered);
    connect(exitAction, &QAction::triggered, this, &QWidget::close);

    // Меню "Режим" дублює дії з панелі інструментів
    QMenu *modeMenu = menuBar()->addMenu("Режим");
    modeMenu->addAction(toolBar->BrightnessAction());
    modeMenu->addAction(toolBar->ContrastAction());
    modeMenu->addAction(toolBar->RgbAction());
    modeMenu->addSeparator();
    modeMenu->addAction(toolBar->ResetAction());

    QMenu *helpMenu = menuBar()->addMenu("Довідка");
    QAction *aboutAction = helpMenu->addAction("Про програму");
    connect(aboutAction, &QAction::triggered, this, &MainWindow::OnAboutTriggered);
}

void MainWindow::SetupControlPanel() {
    controlPanel = new QFrame(this);
    controlPanel->setFrameShape(QFrame::StyledPanel);
    controlPanel->setVisible(false);

    QVBoxLayout *panelLayout = new QVBoxLayout(controlPanel);
    panelLayout->setContentsMargins(8, 6, 8, 6);
    panelLayout->setSpacing(0);

    controlStack = new QStackedWidget(controlPanel);
    panelLayout->addWidget(controlStack);

    // Сторінка 0: Світлота (-255..255)
    QWidget *brightnessPage = new QWidget(controlStack);
    QGridLayout *brightnessGrid = new QGridLayout(brightnessPage);
    brightnessGrid->setContentsMargins(0, 0, 0, 0);
    brightnessGrid->setColumnStretch(1, 1);
    AddSliderControlRow(
        brightnessGrid, 0, "Світлота:", -255, 255,
        brightnessPage, brightnessSlider, brightnessValueLabel,
        this, &MainWindow::OnSlidersChanged);
    controlStack->addWidget(brightnessPage);

    // Сторінка 1: Контраст (-100..100)
    QWidget *contrastPage = new QWidget(controlStack);
    QGridLayout *contrastGrid = new QGridLayout(contrastPage);
    contrastGrid->setContentsMargins(0, 0, 0, 0);
    contrastGrid->setColumnStretch(1, 1);
    AddSliderControlRow(
        contrastGrid, 0, "Контраст:", -100, 100,
        contrastPage, contrastSlider, contrastValueLabel,
        this, &MainWindow::OnSlidersChanged);
    controlStack->addWidget(contrastPage);

    // Сторінка 2: Корекція RGB (-255..255)
    QWidget *rgbPage = new QWidget(controlStack);
    QGridLayout *rgbGrid = new QGridLayout(rgbPage);
    rgbGrid->setContentsMargins(0, 0, 0, 0);
    rgbGrid->setColumnStretch(1, 1);
    AddSliderControlRow(
        rgbGrid, 0, "Червоний (R):", -255, 255,
        rgbPage, redSlider, redValueLabel,
        this, &MainWindow::OnSlidersChanged);
    AddSliderControlRow(
        rgbGrid, 1, "Зелений (G):", -255, 255,
        rgbPage, greenSlider, greenValueLabel,
        this, &MainWindow::OnSlidersChanged);
    AddSliderControlRow(
        rgbGrid, 2, "Синій (B):", -255, 255,
        rgbPage, blueSlider, blueValueLabel,
        this, &MainWindow::OnSlidersChanged);
    controlStack->addWidget(rgbPage);
}

void MainWindow::SyncControlsFromSettings() {
    const FilterSettings &s = processor.Settings();
    const auto updateSliderAndLabel = [](QSlider *slider, QLabel *label, int value) {
        const QSignalBlocker blocker(slider);
        slider->setValue(value);
        label->setText(FormatSignedValue(value));
    };

    updateSliderAndLabel(brightnessSlider, brightnessValueLabel, s.brightness);
    updateSliderAndLabel(contrastSlider, contrastValueLabel, s.contrast);
    updateSliderAndLabel(redSlider, redValueLabel, s.deltaR);
    updateSliderAndLabel(greenSlider, greenValueLabel, s.deltaG);
    updateSliderAndLabel(blueSlider, blueValueLabel, s.deltaB);
}

void MainWindow::UpdateStatusBar() {
    if (!processor.HasImage()) {
        statusBar()->showMessage("Зображення не завантажено — відкрийте 24-бітний BMP-файл");
        return;
    }

    const QString fileName = QFileInfo(currentFilePath).fileName();
    const FilterSettings &s = processor.Settings();
    const QString statusText =
        QString("%1 | %2 x %3, 24 біт BMP | Світлота: %4 | Контраст: %5 | RGB: (%6, %7, %8)")
            .arg(fileName)
            .arg(processor.CurrentImage().Width())
            .arg(processor.CurrentImage().Height())
            .arg(s.brightness)
            .arg(s.contrast)
            .arg(s.deltaR)
            .arg(s.deltaG)
            .arg(s.deltaB);
    statusBar()->showMessage(statusText);
}
