#ifndef SHAPE_H
#define SHAPE_H

#include <QColor>
#include <QRect>
#include <QString>

class QPainter;

// Базовий абстрактний клас для всіх геометричних фігур графічного редактора
class Shape {
protected:
    long xs1 = 0;
    long ys1 = 0;
    long xs2 = 0;
    long ys2 = 0;

    // Допоміжний прямокутник із нормалізованими координатами лівого верхнього кута та розмірами
    QRect normalizedRect() const;

public:
    virtual ~Shape() = default;

    // Встановлення та отримання координат фігури
    void Set(long x1, long y1, long x2, long y2);
    long X1() const;
    long Y1() const;
    long X2() const;
    long Y2() const;

    // Перетворення початкових і кінцевих координат миші у внутрішні координати фігури
    virtual void SetFromInput(long xStart, long yStart, long xEnd, long yEnd);

    // Охоплюючий прямокутник фігури (використовується для підсвічування виділення)
    virtual QRect BoundingRect() const;

    // Поліморфне відображення готової фігури та її «гумового» сліду
    virtual void Show(QPainter &painter) = 0;
    virtual void ShowRubber(QPainter &painter);

    // Назва типу фігури українською мовою та фабричний метод-прототип
    virtual QString Name() const = 0;
    virtual Shape *CreateEmpty() const = 0;
};

// Фігура «Точка»
class PointShape : public virtual Shape {
public:
    void SetFromInput(long xStart, long yStart, long xEnd, long yEnd) override;
    QRect BoundingRect() const override;
    void Show(QPainter &painter) override;
    void ShowRubber(QPainter &painter) override;
    QString Name() const override;
    Shape *CreateEmpty() const override;
};

// Фігура «Лінія»
class LineShape : public virtual Shape {
public:
    void Show(QPainter &painter) override;
    void ShowRubber(QPainter &painter) override;
    QString Name() const override;
    Shape *CreateEmpty() const override;
};

// Фігура «Прямокутник» (введення від центру до кута, чорний контур і рожеве заповнення)
class RectShape : public virtual Shape {
protected:
    // Прапорець керує заповненням, щоб CubeShape міг малювати прозорі грані каркасу
    bool useFill = true;

public:
    void SetFromInput(long xStart, long yStart, long xEnd, long yEnd) override;
    void Show(QPainter &painter) override;
    void ShowRubber(QPainter &painter) override;
    QString Name() const override;
    Shape *CreateEmpty() const override;
};

// Фігура «Еліпс» (введення по двох протилежних кутах, за замовчуванням без заповнення)
class EllipseShape : public virtual Shape {
protected:
    bool useFill = false;
    QColor fillColor = Qt::white;

public:
    void Show(QPainter &painter) override;
    void ShowRubber(QPainter &painter) override;
    QString Name() const override;
    Shape *CreateEmpty() const override;
};

// Складена фігура «Лінія з кружечками» (множинне успадкування з віртуальним базовим Shape)
class LineOOShape : public LineShape, public EllipseShape {
private:
    void drawDumbbell(QPainter &painter, bool rubber);

public:
    QRect BoundingRect() const override;
    void Show(QPainter &painter) override;
    void ShowRubber(QPainter &painter) override;
    QString Name() const override;
    Shape *CreateEmpty() const override;
};

// Складена фігура «Каркас куба» (множинне успадкування RectShape та LineShape)
class CubeShape : public RectShape, public LineShape {
private:
    void drawWireframe(QPainter &painter, bool rubber);

public:
    void SetFromInput(long xStart, long yStart, long xEnd, long yEnd) override;
    QRect BoundingRect() const override;
    void Show(QPainter &painter) override;
    void ShowRubber(QPainter &painter) override;
    QString Name() const override;
    Shape *CreateEmpty() const override;
};

#endif // SHAPE_H
