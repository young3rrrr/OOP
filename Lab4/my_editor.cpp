#include "my_editor.h"
#include "shape.h"

#include <QAction>
#include <QMenu>
#include <QPainter>

MyEditor::MyEditor() {
    pcshape = new Shape *[MAX_SHAPES]{nullptr};
}

MyEditor::~MyEditor() {
    if (pcshape) {
        for (int i = 0; i < shapeCount; ++i) {
            delete pcshape[i];
            pcshape[i] = nullptr;
        }
        delete[] pcshape;
        pcshape = nullptr;
    }
    shapeCount = 0;

    delete currentProto;
    currentProto = nullptr;
}

void MyEditor::addShape(Shape *shape) {
    if (!shape) {
        return;
    }
    // Захист від переповнення динамічного масиву понад MAX_SHAPES
    if (pcshape && shapeCount < MAX_SHAPES) {
        pcshape[shapeCount++] = shape;
    } else {
        delete shape;
    }
}

void MyEditor::Start(Shape *proto) {
    if (currentProto == proto) {
        isDrawing = false;
        return;
    }
    delete currentProto;
    currentProto = proto;
    isDrawing = false;
}

void MyEditor::OnLBdown(int x, int y) {
    if (!currentProto) {
        return;
    }
    xstart = xend = x;
    ystart = yend = y;
    isDrawing = true;
}

void MyEditor::OnMouseMove(int x, int y) {
    if (isDrawing) {
        xend = x;
        yend = y;
    }
}

void MyEditor::OnLBup(int x, int y) {
    if (!isDrawing || !currentProto) {
        return;
    }
    xend = x;
    yend = y;
    isDrawing = false;

    // Створюємо реальний екземпляр фігури поліморфно через фабричний метод прототипу
    Shape *shape = currentProto->CreateEmpty();
    if (shape) {
        shape->SetFromInput(xstart, ystart, xend, yend);
        addShape(shape);
    }
}

void MyEditor::OnPaint(QPainter &painter) {
    if (pcshape) {
        for (int i = 0; i < shapeCount; ++i) {
            if (pcshape[i]) {
                pcshape[i]->Show(painter);
            }
        }
    }

    // Малювання «гумового» сліду поточної фігури під час перетягування миші
    if (isDrawing && currentProto) {
        painter.save();
        currentProto->SetFromInput(xstart, ystart, xend, yend);
        currentProto->ShowRubber(painter);
        painter.restore();
    }
}

void MyEditor::OnInitMenuPopup(QMenu *menu) const {
    if (!menu) {
        return;
    }
    const QString activeName = CurrentShapeName();
    for (QAction *action : menu->actions()) {
        if (action) {
            action->setChecked(currentProto != nullptr && action->text() == activeName);
        }
    }
}

QString MyEditor::CurrentShapeName() const {
    return currentProto ? currentProto->Name() : QString();
}

int MyEditor::ShapeCount() const {
    return shapeCount;
}
