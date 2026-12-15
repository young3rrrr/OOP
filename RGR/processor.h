#ifndef PROCESSOR_H
#define PROCESSOR_H

#include "files.h"
#include <cstdint>

// Параметри корекції зображення відносно оригіналу
struct FilterSettings {
    int brightness = 0; // Діапазон: [-255, +255]
    int contrast = 0;   // Діапазон: [-100, +100]
    int deltaR = 0;     // Діапазон: [-255, +255]
    int deltaG = 0;     // Діапазон: [-255, +255]
    int deltaB = 0;     // Діапазон: [-255, +255]

    bool IsDefault() const;
    void Reset();
};

// Базовий абстрактний клас фільтра обробки зображення
class ImageFilter {
public:
    virtual ~ImageFilter() = default;

    // Чисто віртуальний метод застосування фільтра до зображення
    virtual void ApplyInPlace(BmpImage &image) const = 0;

    // Обмеження значення каналу діапазоном [0, 255]
    static uint8_t ClampByte(int value);
};

// Фільтр зміни світлоти зображення
class BrightnessFilter : public ImageFilter {
public:
    explicit BrightnessFilter(int delta);
    void ApplyInPlace(BmpImage &image) const override;

private:
    int delta = 0;
};

// Фільтр зміни контрасту зображення
class ContrastFilter : public ImageFilter {
public:
    explicit ContrastFilter(int contrast);
    void ApplyInPlace(BmpImage &image) const override;

private:
    int contrast = 0;
};

// Фільтр корекції колірних компонент R, G, B
class RgbFilter : public ImageFilter {
public:
    RgbFilter(int deltaR, int deltaG, int deltaB);
    void ApplyInPlace(BmpImage &image) const override;

private:
    int deltaR = 0;
    int deltaG = 0;
    int deltaB = 0;
};

// Клас керування недеструктивною обробкою растрового зображення
class ImageProcessor {
public:
    void SetOriginal(const BmpImage &image);
    bool HasImage() const;

    const BmpImage &OriginalImage() const;
    const BmpImage &CurrentImage() const;
    const FilterSettings &Settings() const;

    void ApplySettings(const FilterSettings &newSettings);
    void Reset();

private:
    BmpImage originalImage;
    BmpImage currentImage;
    FilterSettings settings;
};

#endif // PROCESSOR_H
