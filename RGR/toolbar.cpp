#include "toolbar.h"

#include <QAction>
#include <QCursor>
#include <QIcon>
#include <QSignalBlocker>
#include <QSize>
#include <QToolTip>

ImageToolBar::ImageToolBar(QWidget *parent) : QToolBar(parent) {
    setWindowTitle("Панель інструментів");
    setMovable(false);
    setFloatable(false);
    setIconSize(QSize(24, 24));
    setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    auto createAction = [this](const QString &iconPath,
                               const QString &text,
                               const QString &toolTip,
                               bool checkable) -> QAction * {
        QAction *action = addAction(QIcon(iconPath), text);
        action->setCheckable(checkable);
        action->setToolTip(toolTip);
        connect(action, &QAction::hovered, this, [this, action]() {
            OnActionHovered(action);
        });
        return action;
    };

    brightnessAction = createAction(
        ":/icons/brightness.png",
        "Світлота",
        "Зміна світлоти зображення (-255..+255)",
        true);
    contrastAction = createAction(
        ":/icons/contrast.png",
        "Контраст",
        "Зміна контрасту зображення (-100..+100)",
        true);
    rgbAction = createAction(
        ":/icons/rgb.png",
        "Корекція RGB",
        "Корекція колірних компонент R, G, B (-255..+255)",
        true);

    addSeparator();

    resetAction = createAction(
        ":/icons/reset.png",
        "Скинути",
        "Скинути всі зміни до початкового зображення",
        false);

    connect(brightnessAction, &QAction::triggered, this, [this](bool checked) {
        OnModeActionTriggered(EditMode::Brightness, checked);
    });
    connect(contrastAction, &QAction::triggered, this, [this](bool checked) {
        OnModeActionTriggered(EditMode::Contrast, checked);
    });
    connect(rgbAction, &QAction::triggered, this, [this](bool checked) {
        OnModeActionTriggered(EditMode::Rgb, checked);
    });
    connect(resetAction, &QAction::triggered, this, &ImageToolBar::resetRequested);
}

EditMode ImageToolBar::CurrentMode() const {
    return currentMode;
}

void ImageToolBar::SetMode(EditMode mode) {
    const bool changed = (currentMode != mode);
    currentMode = mode;
    UpdateActionStates();
    if (changed) {
        emit modeChanged(currentMode);
    }
}

void ImageToolBar::SetEditingEnabled(bool enabled) {
    brightnessAction->setEnabled(enabled);
    contrastAction->setEnabled(enabled);
    rgbAction->setEnabled(enabled);
    resetAction->setEnabled(enabled);

    if (!enabled) {
        SetMode(EditMode::None);
    }
}

QAction *ImageToolBar::BrightnessAction() const {
    return brightnessAction;
}

QAction *ImageToolBar::ContrastAction() const {
    return contrastAction;
}

QAction *ImageToolBar::RgbAction() const {
    return rgbAction;
}

QAction *ImageToolBar::ResetAction() const {
    return resetAction;
}

void ImageToolBar::OnActionHovered(QAction *action) {
    if (action && !action->toolTip().isEmpty()) {
        QToolTip::showText(QCursor::pos(), action->toolTip(), this);
    }
}

void ImageToolBar::OnModeActionTriggered(EditMode mode, bool checked) {
    if (checked) {
        SetMode(mode);
    } else {
        SetMode(EditMode::None);
    }
}

void ImageToolBar::UpdateActionStates() {
    const QSignalBlocker blockBrightness(brightnessAction);
    const QSignalBlocker blockContrast(contrastAction);
    const QSignalBlocker blockRgb(rgbAction);

    brightnessAction->setChecked(currentMode == EditMode::Brightness);
    contrastAction->setChecked(currentMode == EditMode::Contrast);
    rgbAction->setChecked(currentMode == EditMode::Rgb);
}
