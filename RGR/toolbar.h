#ifndef TOOLBAR_H
#define TOOLBAR_H

#include <QToolBar>

class QAction;

// Активний режим редагування зображення
enum class EditMode {
    None,
    Brightness,
    Contrast,
    Rgb
};

// Панель інструментів вибору режиму обробки зображення та скидання змін
class ImageToolBar : public QToolBar {
    Q_OBJECT

public:
    explicit ImageToolBar(QWidget *parent = nullptr);
    ~ImageToolBar() override = default;

    EditMode CurrentMode() const;
    void SetMode(EditMode mode);
    void SetEditingEnabled(bool enabled);

    QAction *BrightnessAction() const;
    QAction *ContrastAction() const;
    QAction *RgbAction() const;
    QAction *ResetAction() const;

signals:
    void modeChanged(EditMode mode);
    void resetRequested();

private slots:
    void OnActionHovered(QAction *action);

private:
    void OnModeActionTriggered(EditMode mode, bool checked);
    void UpdateActionStates();

    EditMode currentMode = EditMode::None;
    QAction *brightnessAction = nullptr;
    QAction *contrastAction = nullptr;
    QAction *rgbAction = nullptr;
    QAction *resetAction = nullptr;
};

#endif // TOOLBAR_H
