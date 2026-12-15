#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "processor.h"
#include "toolbar.h"

#include <QMainWindow>
#include <QString>

class ImageViewer;
class QAction;
class QFrame;
class QLabel;
class QSlider;
class QStackedWidget;

// Головне вікно програми для обробки 24-бітних BMP зображень
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

    // Нормалізація розширення .bmp для шляху збереження
    static QString EnsureBmpExtension(const QString &filePath);

    // Програмне завантаження та збереження зображень (без модальних діалогів)
    bool LoadBmpFromPath(const QString &filePath, QString *errorOut = nullptr);
    bool SaveBmpToPath(const QString &filePath, QString *errorOut = nullptr);

    // Програмне керування параметрами фільтрів
    void SetFilterSettings(const FilterSettings &settings);
    FilterSettings CurrentFilterSettings() const;

    ImageToolBar *ToolBarWidget() const;
    ImageViewer *ViewerWidget() const;
    QString CurrentFilePath() const;

private slots:
    void OnOpenTriggered();
    void OnSaveTriggered();
    void OnSaveAsTriggered();
    void OnAboutTriggered();
    void OnModeChanged(EditMode mode);
    void OnResetRequested();
    void OnSlidersChanged();

private:
    void SetupMenus();
    void SetupControlPanel();
    void SyncControlsFromSettings();
    void UpdateStatusBar();

    ImageProcessor processor;
    QString currentFilePath;

    ImageToolBar *toolBar = nullptr;
    ImageViewer *viewer = nullptr;

    QAction *openAction = nullptr;
    QAction *saveAction = nullptr;
    QAction *saveAsAction = nullptr;
    QAction *exitAction = nullptr;

    QFrame *controlPanel = nullptr;
    QStackedWidget *controlStack = nullptr;

    QSlider *brightnessSlider = nullptr;
    QLabel *brightnessValueLabel = nullptr;

    QSlider *contrastSlider = nullptr;
    QLabel *contrastValueLabel = nullptr;

    QSlider *redSlider = nullptr;
    QLabel *redValueLabel = nullptr;
    QSlider *greenSlider = nullptr;
    QLabel *greenValueLabel = nullptr;
    QSlider *blueSlider = nullptr;
    QLabel *blueValueLabel = nullptr;
};

#endif // MAINWINDOW_H
