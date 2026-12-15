#ifndef MY_EDITOR_H
#define MY_EDITOR_H

#include <QString>

class QMenu;
class QPainter;
class Shape;

// Поліморфний редактор графічних об'єктів (варіант Ж = 26 — парний: динамічний об'єкт)
class MyEditor {
private:
    static constexpr int MAX_SHAPES = 127;

    Shape **pcshape = nullptr;
    int shapeCount = 0;
    Shape *currentProto = nullptr;

    int xstart = 0;
    int ystart = 0;
    int xend = 0;
    int yend = 0;
    bool isDrawing = false;

    void addShape(Shape *shape);

public:
    MyEditor();
    ~MyEditor();

    MyEditor(const MyEditor &) = delete;
    MyEditor &operator=(const MyEditor &) = delete;

    // Вибір поточного типу фігури за прототипом (приймає право власності на proto)
    void Start(Shape *proto);

    // Обробка подій лівої кнопки миші та перемалювання сцени
    void OnLBdown(int x, int y);
    void OnLBup(int x, int y);
    void OnMouseMove(int x, int y);
    void OnPaint(QPainter &painter);

    // Синхронізація позначки активного пункту в меню «Об'єкти»
    void OnInitMenuPopup(QMenu *menu) const;

    QString CurrentShapeName() const;
    int ShapeCount() const;
};

#endif // MY_EDITOR_H
