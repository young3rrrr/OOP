#include "processor.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>

namespace {

// Обмеження цілочисельного параметра заданим діапазоном [minVal, maxVal]
int ClampInt(int value, int minVal, int maxVal) {
    return std::clamp(value, minVal, maxVal);
}

// Застосовує попіксельне перетворення до всіх пікселів зображення
template <typename TransformFn>
void ApplyPixelTransform(BmpImage &image, TransformFn &&transform) {
    if (image.IsEmpty()) {
        return;
    }

    const int width = image.Width();
    const int height = image.Height();
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            image.SetPixel(x, y, transform(image.GetPixel(x, y)));
        }
    }
}

} // namespace

bool FilterSettings::IsDefault() const {
    return brightness == 0 &&
           contrast == 0 &&
           deltaR == 0 &&
           deltaG == 0 &&
           deltaB == 0;
}

void FilterSettings::Reset() {
    brightness = 0;
    contrast = 0;
    deltaR = 0;
    deltaG = 0;
    deltaB = 0;
}

uint8_t ImageFilter::ClampByte(int value) {
    if (value < 0) {
        return 0;
    }
    if (value > 255) {
        return 255;
    }
    return static_cast<uint8_t>(value);
}

BrightnessFilter::BrightnessFilter(int delta)
    : delta(ClampInt(delta, -255, 255)) {
}

void BrightnessFilter::ApplyInPlace(BmpImage &image) const {
    if (image.IsEmpty() || delta == 0) {
        return;
    }

    ApplyPixelTransform(image, [this](const RgbPixel &px) {
        return RgbPixel{
            ClampByte(static_cast<int>(px.r) + delta),
            ClampByte(static_cast<int>(px.g) + delta),
            ClampByte(static_cast<int>(px.b) + delta)
        };
    });
}

ContrastFilter::ContrastFilter(int contrast)
    : contrast(ClampInt(contrast, -100, 100)) {
}

void ContrastFilter::ApplyInPlace(BmpImage &image) const {
    if (image.IsEmpty() || contrast == 0) {
        return;
    }

    // Попередній розрахунок таблиці відповідності (LUT) для швидкої обробки
    const double c = static_cast<double>(contrast) * 2.55;
    const double factor = (259.0 * (c + 255.0)) / (255.0 * (259.0 - c));

    std::array<uint8_t, 256> lut{};
    for (int i = 0; i < 256; ++i) {
        const double transformed = factor * (static_cast<double>(i - 128)) + 128.0;
        lut[static_cast<std::size_t>(i)] = ClampByte(static_cast<int>(std::lround(transformed)));
    }

    ApplyPixelTransform(image, [&lut](const RgbPixel &px) {
        return RgbPixel{
            lut[px.r],
            lut[px.g],
            lut[px.b]
        };
    });
}

RgbFilter::RgbFilter(int deltaR, int deltaG, int deltaB)
    : deltaR(ClampInt(deltaR, -255, 255)),
      deltaG(ClampInt(deltaG, -255, 255)),
      deltaB(ClampInt(deltaB, -255, 255)) {
}

void RgbFilter::ApplyInPlace(BmpImage &image) const {
    if (image.IsEmpty() || (deltaR == 0 && deltaG == 0 && deltaB == 0)) {
        return;
    }

    ApplyPixelTransform(image, [this](const RgbPixel &px) {
        return RgbPixel{
            ClampByte(static_cast<int>(px.r) + deltaR),
            ClampByte(static_cast<int>(px.g) + deltaG),
            ClampByte(static_cast<int>(px.b) + deltaB)
        };
    });
}

void ImageProcessor::SetOriginal(const BmpImage &image) {
    originalImage = image;
    currentImage = image;
    settings.Reset();
}

bool ImageProcessor::HasImage() const {
    return !originalImage.IsEmpty();
}

const BmpImage &ImageProcessor::OriginalImage() const {
    return originalImage;
}

const BmpImage &ImageProcessor::CurrentImage() const {
    return currentImage;
}

const FilterSettings &ImageProcessor::Settings() const {
    return settings;
}

void ImageProcessor::ApplySettings(const FilterSettings &newSettings) {
    // Нормалізація параметрів у допустимі діапазони
    settings.brightness = ClampInt(newSettings.brightness, -255, 255);
    settings.contrast = ClampInt(newSettings.contrast, -100, 100);
    settings.deltaR = ClampInt(newSettings.deltaR, -255, 255);
    settings.deltaG = ClampInt(newSettings.deltaG, -255, 255);
    settings.deltaB = ClampInt(newSettings.deltaB, -255, 255);

    if (originalImage.IsEmpty()) {
        return;
    }

    currentImage = originalImage;

    std::vector<std::unique_ptr<ImageFilter>> filters;
    if (settings.brightness != 0) {
        filters.push_back(std::make_unique<BrightnessFilter>(settings.brightness));
    }
    if (settings.contrast != 0) {
        filters.push_back(std::make_unique<ContrastFilter>(settings.contrast));
    }
    if (settings.deltaR != 0 || settings.deltaG != 0 || settings.deltaB != 0) {
        filters.push_back(std::make_unique<RgbFilter>(settings.deltaR, settings.deltaG, settings.deltaB));
    }

    for (const auto &filter : filters) {
        filter->ApplyInPlace(currentImage);
    }
}

void ImageProcessor::Reset() {
    settings.Reset();
    currentImage = originalImage;
}
