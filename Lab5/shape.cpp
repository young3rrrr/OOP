#include "shape.h"

#include <QBrush>
#include <QPainter>
#include <QPen>
#include <QtGlobal>

namespace {
constexpr long kEndpointRadius = 6;
} // namespace

// --- Базовий клас Shape ---

QRect Shape::normalizedRect() const {
    const int x = static_cast<int>(qMin(xs1, xs2));
    const int y = static_cast<int>(qMin(ys1, ys2));
    const int w = static_cast<int>(qAbs(xs2 - xs1));
    const int h = static_cast<int>(qAbs(ys2 - ys1));
    return QRect(x, y, w, h);
}

void Shape::Set(long x1, long y1, long x2, long y2) {
    xs1 = x1;
    ys1 = y1;
    xs2 = x2;
    ys2 = y2;
}

long Shape::X1() const {
    return xs1;
}

long Shape::Y1() const {
    return ys1;
}

long Shape::X2() const {
    return xs2;
}

long Shape::Y2() const {
    return ys2;
}

void Shape::SetFromInput(long xStart, long yStart, long xEnd, long yEnd) {
    Set(xStart, yStart, xEnd, yEnd);
}

QRect Shape::BoundingRect() const {
    const QRect r = normalizedRect();
    return QRect(r.x(), r.y(), qMax(1, r.width()), qMax(1, r.height()));
}

void Shape::ShowRubber(QPainter &painter) {
    painter.setPen(QPen(Qt::black, 1, Qt::DashLine));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(normalizedRect());
}

// --- PointShape ---

void PointShape::SetFromInput(long xStart, long yStart, long, long) {
    Set(xStart, yStart, xStart, yStart);
}

QRect PointShape::BoundingRect() const {
    return QRect(static_cast<int>(xs1) - 3, static_cast<int>(ys1) - 3, 7, 7);
}

void PointShape::Show(QPainter &painter) {
    painter.setPen(QPen(Qt::black, 3, Qt::SolidLine, Qt::RoundCap));
    painter.drawPoint(static_cast<int>(xs1), static_cast<int>(ys1));
}

void PointShape::ShowRubber(QPainter &) {
    // Для крапки «гумовий» слід під час утримування кнопки не потрібен
}

QString PointShape::Name() const {
    return "Точка";
}

Shape *PointShape::CreateEmpty() const {
    return new PointShape();
}

// --- LineShape ---

void LineShape::Show(QPainter &painter) {
    painter.setPen(QPen(Qt::black, 1));
    painter.drawLine(static_cast<int>(xs1), static_cast<int>(ys1),
                     static_cast<int>(xs2), static_cast<int>(ys2));
}

void LineShape::ShowRubber(QPainter &painter) {
    painter.setPen(QPen(Qt::black, 1, Qt::DashLine));
    painter.drawLine(static_cast<int>(xs1), static_cast<int>(ys1),
                     static_cast<int>(xs2), static_cast<int>(ys2));
}

QString LineShape::Name() const {
    return "Лінія";
}

Shape *LineShape::CreateEmpty() const {
    return new LineShape();
}

// --- RectShape ---

void RectShape::SetFromInput(long xStart, long yStart, long xEnd, long yEnd) {
    // Увід прямокутника від центру (xStart, yStart) до кута (xEnd, yEnd) як у Lab3
    Set(2 * xStart - xEnd, 2 * yStart - yEnd, xEnd, yEnd);
}

void RectShape::Show(QPainter &painter) {
    painter.setPen(QPen(Qt::black, 1));
    painter.setBrush(useFill ? QBrush(QColor(255, 182, 193)) : QBrush(Qt::NoBrush));
    painter.drawRect(normalizedRect());
}

void RectShape::ShowRubber(QPainter &painter) {
    painter.setPen(QPen(Qt::black, 1, Qt::DashLine));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(normalizedRect());
}

QString RectShape::Name() const {
    return "Прямокутник";
}

Shape *RectShape::CreateEmpty() const {
    return new RectShape();
}

// --- EllipseShape ---

void EllipseShape::Show(QPainter &painter) {
    painter.setPen(QPen(Qt::black, 1));
    painter.setBrush(useFill ? QBrush(fillColor) : QBrush(Qt::NoBrush));
    painter.drawEllipse(normalizedRect());
}

void EllipseShape::ShowRubber(QPainter &painter) {
    painter.setPen(QPen(Qt::black, 1, Qt::DashLine));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(normalizedRect());
}

QString EllipseShape::Name() const {
    return "Еліпс";
}

Shape *EllipseShape::CreateEmpty() const {
    return new EllipseShape();
}

// --- LineOOShape ---

void LineOOShape::drawDumbbell(QPainter &painter, bool rubber) {
    const long origX1 = xs1;
    const long origY1 = ys1;
    const long origX2 = xs2;
    const long origY2 = ys2;

    if (rubber) {
        LineShape::ShowRubber(painter);
    } else {
        LineShape::Show(painter);
    }

    const bool prevFill = EllipseShape::useFill;
    const QColor prevColor = EllipseShape::fillColor;
    EllipseShape::useFill = !rubber;
    EllipseShape::fillColor = Qt::white;

    auto drawEndpoint = [&](long cx, long cy) {
        Set(cx - kEndpointRadius, cy - kEndpointRadius,
            cx + kEndpointRadius, cy + kEndpointRadius);
        if (rubber) {
            EllipseShape::ShowRubber(painter);
        } else {
            EllipseShape::Show(painter);
        }
    };

    drawEndpoint(origX1, origY1);
    drawEndpoint(origX2, origY2);

    EllipseShape::useFill = prevFill;
    EllipseShape::fillColor = prevColor;
    Set(origX1, origY1, origX2, origY2);
}

QRect LineOOShape::BoundingRect() const {
    const int minX = static_cast<int>(qMin(xs1, xs2) - kEndpointRadius);
    const int minY = static_cast<int>(qMin(ys1, ys2) - kEndpointRadius);
    const int maxX = static_cast<int>(qMax(xs1, xs2) + kEndpointRadius);
    const int maxY = static_cast<int>(qMax(ys1, ys2) + kEndpointRadius);
    return QRect(minX, minY, qMax(1, maxX - minX), qMax(1, maxY - minY));
}

void LineOOShape::Show(QPainter &painter) {
    drawDumbbell(painter, false);
}

void LineOOShape::ShowRubber(QPainter &painter) {
    drawDumbbell(painter, true);
}

QString LineOOShape::Name() const {
    return "Лінія з кружечками";
}

Shape *LineOOShape::CreateEmpty() const {
    return new LineOOShape();
}

// --- CubeShape ---

void CubeShape::SetFromInput(long xStart, long yStart, long xEnd, long yEnd) {
    // Явно перевизначаємо режим вводу (по двох протилежних кутах охоплюючої коробки)
    Shape::SetFromInput(xStart, yStart, xEnd, yEnd);
}

QRect CubeShape::BoundingRect() const {
    return Shape::BoundingRect();
}

void CubeShape::drawWireframe(QPainter &painter, bool rubber) {
    const long origX1 = xs1;
    const long origY1 = ys1;
    const long origX2 = xs2;
    const long origY2 = ys2;

    const long left = qMin(origX1, origX2);
    const long top = qMin(origY1, origY2);
    const long right = qMax(origX1, origX2);
    const long bottom = qMax(origY1, origY2);
    const long dx = (right - left) / 4;
    const long dy = (bottom - top) / 4;

    const bool prevFill = RectShape::useFill;
    RectShape::useFill = false;

    auto drawFace = [&](long x1, long y1, long x2, long y2) {
        Set(x1, y1, x2, y2);
        if (rubber) {
            RectShape::ShowRubber(painter);
        } else {
            RectShape::Show(painter);
        }
    };
    auto drawEdge = [&](long x1, long y1, long x2, long y2) {
        Set(x1, y1, x2, y2);
        if (rubber) {
            LineShape::ShowRubber(painter);
        } else {
            LineShape::Show(painter);
        }
    };

    // Передня та задня грані каркасу через RectShape::Show без заливки
    drawFace(left, top + dy, right - dx, bottom);
    drawFace(left + dx, top, right, bottom - dy);
    RectShape::useFill = prevFill;

    // Чотири бічні ребра каркасу куба через LineShape::Show
    drawEdge(left, top + dy, left + dx, top);
    drawEdge(right - dx, top + dy, right, top);
    drawEdge(left, bottom, left + dx, bottom - dy);
    drawEdge(right - dx, bottom, right, bottom - dy);

    Set(origX1, origY1, origX2, origY2);
}

void CubeShape::Show(QPainter &painter) {
    drawWireframe(painter, false);
}

void CubeShape::ShowRubber(QPainter &painter) {
    drawWireframe(painter, true);
}

QString CubeShape::Name() const {
    return "Каркас куба";
}

Shape *CubeShape::CreateEmpty() const {
    return new CubeShape();
}
