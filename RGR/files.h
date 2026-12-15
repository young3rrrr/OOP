#ifndef FILES_H
#define FILES_H

#include <QImage>
#include <QString>
#include <cstdint>
#include <vector>

// Структура одного пікселя у форматі RGB (24 біти)
struct RgbPixel {
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
};

// Клас растрового зображення в пам'яті програми
class BmpImage {
public:
    BmpImage() = default;
    BmpImage(int width, int height);

    int Width() const;
    int Height() const;
    bool IsEmpty() const;

    RgbPixel GetPixel(int x, int y) const;
    void SetPixel(int x, int y, RgbPixel pixel);

    // Конвертація буфера пікселів у QImage (Format_RGB888) виключно для відображення на екрані
    QImage ToQImage() const;

private:
    int width = 0;
    int height = 0;
    std::vector<RgbPixel> pixels;
};

// Клас модуля Files для читання та запису файлів формату BMP (24 біти на піксель)
class BmpFile {
public:
    static bool Load24BitBmp(const QString &filePath, BmpImage &outImage, QString &errorMessage);
    static bool Save24BitBmp(const QString &filePath, const BmpImage &image, QString &errorMessage);
};

#endif // FILES_H
