#include "my_editor.h"
#include "shape.h"

#include <QByteArray>
#include <QFile>
#include <QList>
#include <QPainter>
#include <QPen>
#include <QPoint>
#include <QRect>
#include <QStringList>

MyEditor *MyEditor::p_instance = nullptr;

MyEditor::MyEditor() {
    pcshape = new Shape *[MAX_SHAPES]{nullptr};

    // Реєструємо стандартні прототипи фігур для поліморфного створення при читанні CSV
    RegisterPrototype(new PointShape());
    RegisterPrototype(new LineShape());
    RegisterPrototype(new RectShape());
    RegisterPrototype(new EllipseShape());
    RegisterPrototype(new LineOOShape());
    RegisterPrototype(new CubeShape());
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

    for (Shape *proto : prototypes) {
        delete proto;
    }
    prototypes.clear();
}

MyEditor *MyEditor::getInstance() {
    if (!p_instance) {
        p_instance = new MyEditor();
    }
    return p_instance;
}

void MyEditor::destroyInstance() {
    delete p_instance;
    p_instance = nullptr;
}

bool MyEditor::hasPrototype(const QString &name) const {
    for (const Shape *proto : prototypes) {
        if (proto && proto->Name() == name) {
            return true;
        }
    }
    return false;
}

void MyEditor::RegisterPrototype(Shape *proto) {
    if (!proto) {
        return;
    }
    if (hasPrototype(proto->Name())) {
        delete proto;
        return;
    }
    prototypes.push_back(proto);
}

Shape *MyEditor::createByName(const QString &name) const {
    for (const Shape *proto : prototypes) {
        if (proto && proto->Name() == name) {
            return proto->CreateEmpty();
        }
    }
    return nullptr;
}

void MyEditor::notifyChanged() {
    if (onChangedCallback) {
        onChangedCallback();
    }
}

void MyEditor::addShape(Shape *shape) {
    if (!shape) {
        return;
    }
    if (pcshape && shapeCount < MAX_SHAPES) {
        pcshape[shapeCount++] = shape;
        notifyChanged();
    } else {
        delete shape;
    }
}

void MyEditor::Start(Shape *proto) {
    if (currentProto == proto) {
        return;
    }
    delete currentProto;
    currentProto = proto;
    isDrawing = false;

    // Автоматично реєструємо новий тип фігури, якщо його ще не було у реєстрі
    if (currentProto && !hasPrototype(currentProto->Name())) {
        RegisterPrototype(currentProto->CreateEmpty());
    }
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

    Shape *shape = currentProto->CreateEmpty();
    if (shape) {
        shape->SetFromInput(xstart, ystart, xend, yend);
        addShape(shape);
    }
}

void MyEditor::OnPaint(QPainter &painter) {
    // 1. Малюємо всі збережені фігури
    if (pcshape) {
        for (int i = 0; i < shapeCount; ++i) {
            if (pcshape[i]) {
                pcshape[i]->Show(painter);
            }
        }
    }

    // 2. Підсвічуємо виділений у таблиці об'єкт (Бонус 1)
    if (pcshape && selectedIndex >= 0 && selectedIndex < shapeCount && pcshape[selectedIndex]) {
        const QRect selRect = pcshape[selectedIndex]->BoundingRect().adjusted(-4, -4, 4, 4);
        painter.save();
        painter.setPen(QPen(QColor(220, 38, 38), 2, Qt::DashLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(selRect);

        constexpr int markerSize = 6;
        const int half = markerSize / 2;
        painter.setPen(QPen(QColor(185, 28, 28), 1));
        painter.setBrush(QColor(239, 68, 68));
        const QPoint corners[4] = {
            selRect.topLeft(),
            selRect.topRight(),
            selRect.bottomLeft(),
            selRect.bottomRight(),
        };
        for (const QPoint &c : corners) {
            painter.drawRect(c.x() - half, c.y() - half, markerSize, markerSize);
        }
        painter.restore();
    }

    // 3. Малюємо «гумовий» слід під час інтерактивного вводу
    if (isDrawing && currentProto) {
        painter.save();
        currentProto->SetFromInput(xstart, ystart, xend, yend);
        currentProto->ShowRubber(painter);
        painter.restore();
    }
}

bool MyEditor::RemoveAt(int index) {
    if (!pcshape || index < 0 || index >= shapeCount) {
        return false;
    }
    delete pcshape[index];
    for (int i = index; i < shapeCount - 1; ++i) {
        pcshape[i] = pcshape[i + 1];
    }
    pcshape[shapeCount - 1] = nullptr;
    --shapeCount;

    if (selectedIndex == index) {
        selectedIndex = -1;
    } else if (selectedIndex > index) {
        --selectedIndex;
    }

    notifyChanged();
    return true;
}

void MyEditor::ClearAll() {
    if (pcshape) {
        for (int i = 0; i < shapeCount; ++i) {
            delete pcshape[i];
            pcshape[i] = nullptr;
        }
    }
    shapeCount = 0;
    selectedIndex = -1;
    isDrawing = false;
    notifyChanged();
}

void MyEditor::SetSelectedIndex(int index) {
    if (index >= 0 && index < shapeCount) {
        selectedIndex = index;
    } else {
        selectedIndex = -1;
    }
}

int MyEditor::SelectedIndex() const {
    return selectedIndex;
}

int MyEditor::ShapeCount() const {
    return shapeCount;
}

const Shape *MyEditor::ShapeAt(int index) const {
    if (!pcshape || index < 0 || index >= shapeCount) {
        return nullptr;
    }
    return pcshape[index];
}

QString MyEditor::CurrentShapeName() const {
    return currentProto ? currentProto->Name() : QString();
}

bool MyEditor::SaveToCsv(const QString &filePath) const {
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }

    QByteArray out;
    out.append("Назва;x1;y1;x2;y2\n");
    if (pcshape) {
        for (int i = 0; i < shapeCount; ++i) {
            if (!pcshape[i]) {
                continue;
            }
            const QString row = QString("%1;%2;%3;%4;%5\n")
                                    .arg(pcshape[i]->Name())
                                    .arg(pcshape[i]->X1())
                                    .arg(pcshape[i]->Y1())
                                    .arg(pcshape[i]->X2())
                                    .arg(pcshape[i]->Y2());
            out.append(row.toUtf8());
        }
    }
    return file.write(out) == out.size();
}

bool MyEditor::LoadFromCsv(const QString &filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }

    QString content = QString::fromUtf8(file.readAll());
    if (content.startsWith(QChar(0xFEFF))) {
        content.remove(0, 1);
    }

    std::vector<Shape *> loaded;
    auto cleanup = [&]() {
        for (Shape *s : loaded) {
            delete s;
        }
        loaded.clear();
    };

    const QStringList lines = content.split('\n');
    bool firstNonEmpty = true;
    for (QString line : lines) {
        line = line.trimmed();
        if (line.isEmpty()) {
            continue;
        }

        const QChar sep = line.contains(';') ? QChar(';') : QChar(',');
        QStringList parts = line.split(sep);
        if (parts.size() != 5) {
            cleanup();
            return false;
        }
        for (QString &part : parts) {
            part = part.trimmed();
            if (part.size() >= 2 && part.startsWith('"') && part.endsWith('"')) {
                part = part.mid(1, part.size() - 2).trimmed();
            }
        }

        if (firstNonEmpty && parts[0].compare("Назва", Qt::CaseInsensitive) == 0) {
            firstNonEmpty = false;
            continue;
        }
        firstNonEmpty = false;

        bool ok1 = false;
        bool ok2 = false;
        bool ok3 = false;
        bool ok4 = false;
        const long x1 = parts[1].toLong(&ok1);
        const long y1 = parts[2].toLong(&ok2);
        const long x2 = parts[3].toLong(&ok3);
        const long y2 = parts[4].toLong(&ok4);
        if (!ok1 || !ok2 || !ok3 || !ok4) {
            cleanup();
            return false;
        }

        Shape *shape = createByName(parts[0]);
        if (!shape) {
            cleanup();
            return false;
        }
        shape->Set(x1, y1, x2, y2);

        if (static_cast<int>(loaded.size()) < MAX_SHAPES) {
            loaded.push_back(shape);
        } else {
            delete shape;
            break;
        }
    }

    if (pcshape) {
        for (int i = 0; i < shapeCount; ++i) {
            delete pcshape[i];
            pcshape[i] = nullptr;
        }
    }
    shapeCount = 0;
    for (Shape *s : loaded) {
        if (pcshape && shapeCount < MAX_SHAPES) {
            pcshape[shapeCount++] = s;
        } else {
            delete s;
        }
    }
    selectedIndex = -1;
    isDrawing = false;

    notifyChanged();
    return true;
}

void MyEditor::SetOnChangedCallback(std::function<void()> cb) {
    onChangedCallback = std::move(cb);
}
