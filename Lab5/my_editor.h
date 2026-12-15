#ifndef MY_EDITOR_H
#define MY_EDITOR_H

#include <QString>
#include <functional>
#include <vector>

class QPainter;
class Shape;

// Класичний Singleton редактора графічних об'єктів (варіант Ж = 26 — парний)
class MyEditor {
private:
    static MyEditor *p_instance;
    static constexpr int MAX_SHAPES = 127;

    Shape **pcshape = nullptr;
    int shapeCount = 0;
    Shape *currentProto = nullptr;
    std::vector<Shape *> prototypes;

    int xstart = 0;
    int ystart = 0;
    int xend = 0;
    int yend = 0;
    bool isDrawing = false;
    int selectedIndex = -1;

    std::function<void()> onChangedCallback;

    MyEditor();
    MyEditor(const MyEditor &) = delete;
    MyEditor &operator=(const MyEditor &) = delete;

    void addShape(Shape *shape);
    bool hasPrototype(const QString &name) const;
    Shape *createByName(const QString &name) const;
    void notifyChanged();

public:
    ~MyEditor();

    // Класичні методи керування єдиним екземпляром
    static MyEditor *getInstance();
    static void destroyInstance();

    // Реєстрація прототипу фігури (дозволяє розширювати ієрархію без зміни MyEditor)
    void RegisterPrototype(Shape *proto);

    // Вибір поточного типу об'єкта за прототипом (приймає право власності на proto)
    void Start(Shape *proto);

    // Обробка подій миші та перемалювання
    void OnLBdown(int x, int y);
    void OnLBup(int x, int y);
    void OnMouseMove(int x, int y);
    void OnPaint(QPainter &painter);

    // Операції з колекцією фігур та виділенням
    bool RemoveAt(int index);
    void ClearAll();
    void SetSelectedIndex(int index);
    int SelectedIndex() const;

    int ShapeCount() const;
    const Shape *ShapeAt(int index) const;
    QString CurrentShapeName() const;

    // Збереження та завантаження множини об'єктів у форматі CSV (Назва;x1;y1;x2;y2)
    bool SaveToCsv(const QString &filePath) const;
    bool LoadFromCsv(const QString &filePath);

    // Зворотний виклик для синхронізації інтерфейсу після змін у масиві об'єктів
    void SetOnChangedCallback(std::function<void()> cb);
};

#endif // MY_EDITOR_H
