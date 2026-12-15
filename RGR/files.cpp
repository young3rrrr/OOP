#include "files.h"

#include <QFile>
#include <array>
#include <cstddef>
#include <limits>
#include <utility>

namespace {

constexpr int32_t kMaxBmpDimension = 16384;
constexpr uint16_t kBmpSignature = 0x4D42u;
constexpr uint32_t kFileHeaderSize = 14u;
constexpr uint32_t kMinInfoHeaderSize = 40u;
constexpr uint32_t kCompressionRgb = 0u;
constexpr int32_t kDefaultPelsPerMeter = 2835;

// Внутрішні структури заголовків BMP для розбору та формування буферів
struct BitmapFileHeader {
    uint16_t bfType = 0;
    uint32_t bfSize = 0;
    uint16_t bfReserved1 = 0;
    uint16_t bfReserved2 = 0;
    uint32_t bfOffBits = 0;
};

struct BitmapInfoHeader {
    uint32_t biSize = 0;
    int32_t biWidth = 0;
    int32_t biHeight = 0;
    uint16_t biPlanes = 0;
    uint16_t biBitCount = 0;
    uint32_t biCompression = 0;
    uint32_t biSizeImage = 0;
    int32_t biXPelsPerMeter = 0;
    int32_t biYPelsPerMeter = 0;
    uint32_t biClrUsed = 0;
    uint32_t biClrImportant = 0;
};

uint16_t ReadU16LE(const uint8_t *data) {
    return static_cast<uint16_t>(data[0]) |
           (static_cast<uint16_t>(data[1]) << 8);
}

uint32_t ReadU32LE(const uint8_t *data) {
    return static_cast<uint32_t>(data[0]) |
           (static_cast<uint32_t>(data[1]) << 8) |
           (static_cast<uint32_t>(data[2]) << 16) |
           (static_cast<uint32_t>(data[3]) << 24);
}

int32_t ReadI32LE(const uint8_t *data) {
    return static_cast<int32_t>(ReadU32LE(data));
}

void WriteU16LE(uint8_t *dst, uint16_t value) {
    dst[0] = static_cast<uint8_t>(value & 0xFFu);
    dst[1] = static_cast<uint8_t>((value >> 8) & 0xFFu);
}

void WriteU32LE(uint8_t *dst, uint32_t value) {
    dst[0] = static_cast<uint8_t>(value & 0xFFu);
    dst[1] = static_cast<uint8_t>((value >> 8) & 0xFFu);
    dst[2] = static_cast<uint8_t>((value >> 16) & 0xFFu);
    dst[3] = static_cast<uint8_t>((value >> 24) & 0xFFu);
}

void WriteI32LE(uint8_t *dst, int32_t value) {
    WriteU32LE(dst, static_cast<uint32_t>(value));
}

// Обчислює довжину рядка пікселів у байтах з вирівнюванням до кратності 4 байтам
uint64_t ComputeRowStride(int width) {
    return ((static_cast<uint64_t>(width) * 3ULL + 3ULL) / 4ULL) * 4ULL;
}

bool ReadAndValidateHeaders(
    QFile &file,
    BitmapFileHeader &fileHeader,
    BitmapInfoHeader &infoHeader,
    int &outWidth,
    int &outHeight,
    bool &outTopDown,
    QString &errorMessage) {
    std::array<uint8_t, kFileHeaderSize> fileHeaderBytes{};
    if (file.read(reinterpret_cast<char *>(fileHeaderBytes.data()), kFileHeaderSize) !=
        static_cast<qint64>(kFileHeaderSize)) {
        errorMessage = "Файл занадто малий або пошкоджений: не вдалося прочитати заголовок BITMAPFILEHEADER.";
        return false;
    }

    fileHeader.bfType = ReadU16LE(&fileHeaderBytes[0]);
    fileHeader.bfSize = ReadU32LE(&fileHeaderBytes[2]);
    fileHeader.bfReserved1 = ReadU16LE(&fileHeaderBytes[6]);
    fileHeader.bfReserved2 = ReadU16LE(&fileHeaderBytes[8]);
    fileHeader.bfOffBits = ReadU32LE(&fileHeaderBytes[10]);

    if (fileHeader.bfType != kBmpSignature) {
        errorMessage = "Файл не є коректним BMP-зображенням (відсутня сигнатура 'BM').";
        return false;
    }

    std::array<uint8_t, kMinInfoHeaderSize> infoBytes{};
    if (file.read(reinterpret_cast<char *>(infoBytes.data()), kMinInfoHeaderSize) !=
        static_cast<qint64>(kMinInfoHeaderSize)) {
        errorMessage = "Файл пошкоджений або занадто малий: не вдалося прочитати заголовок BITMAPINFOHEADER.";
        return false;
    }

    infoHeader.biSize = ReadU32LE(&infoBytes[0]);
    infoHeader.biWidth = ReadI32LE(&infoBytes[4]);
    infoHeader.biHeight = ReadI32LE(&infoBytes[8]);
    infoHeader.biPlanes = ReadU16LE(&infoBytes[12]);
    infoHeader.biBitCount = ReadU16LE(&infoBytes[14]);
    infoHeader.biCompression = ReadU32LE(&infoBytes[16]);
    infoHeader.biSizeImage = ReadU32LE(&infoBytes[20]);
    infoHeader.biXPelsPerMeter = ReadI32LE(&infoBytes[24]);
    infoHeader.biYPelsPerMeter = ReadI32LE(&infoBytes[28]);
    infoHeader.biClrUsed = ReadU32LE(&infoBytes[32]);
    infoHeader.biClrImportant = ReadU32LE(&infoBytes[36]);

    if (infoHeader.biSize < kMinInfoHeaderSize) {
        errorMessage = QString("Непідтримуваний розмір заголовка BITMAPINFOHEADER: %1 байтів (має бути не менше 40).")
                           .arg(infoHeader.biSize);
        return false;
    }

    if (infoHeader.biWidth <= 0 || infoHeader.biWidth > kMaxBmpDimension) {
        errorMessage = QString("Некоректна або непідтримувана ширина зображення: %1 (допустимо від 1 до %2 пікселів).")
                           .arg(infoHeader.biWidth)
                           .arg(kMaxBmpDimension);
        return false;
    }

    const int64_t absHeight = (infoHeader.biHeight < 0)
                                  ? -static_cast<int64_t>(infoHeader.biHeight)
                                  : static_cast<int64_t>(infoHeader.biHeight);
    if (infoHeader.biHeight == 0 || absHeight > kMaxBmpDimension) {
        errorMessage = QString("Некоректна або непідтримувана висота зображення: %1 (допустимо за модулем від 1 до %2 пікселів).")
                           .arg(infoHeader.biHeight)
                           .arg(kMaxBmpDimension);
        return false;
    }

    if (infoHeader.biPlanes != 1) {
        errorMessage = QString("Некоректна кількість колірних площин BMP: %1 (очікується 1).")
                           .arg(infoHeader.biPlanes);
        return false;
    }

    if (infoHeader.biBitCount != 24) {
        errorMessage = QString("Підтримуються лише 24-бітні BMP-файли (у файлі вказано %1 біт/піксель).")
                           .arg(infoHeader.biBitCount);
        return false;
    }

    if (infoHeader.biCompression != kCompressionRgb) {
        errorMessage = QString("Стиснені BMP-зображення не підтримуються (код стиснення: %1, очікується 0 — BI_RGB).")
                           .arg(infoHeader.biCompression);
        return false;
    }

    const uint64_t minOffBits = static_cast<uint64_t>(kFileHeaderSize) + static_cast<uint64_t>(infoHeader.biSize);
    if (fileHeader.bfOffBits < minOffBits) {
        errorMessage = "Некоректне зміщення піксельних даних (bfOffBits) у заголовку BMP.";
        return false;
    }

    const uint64_t rowStride = ComputeRowStride(infoHeader.biWidth);
    const uint64_t requiredBytes = static_cast<uint64_t>(fileHeader.bfOffBits) + rowStride * static_cast<uint64_t>(absHeight);
    if (file.size() < 0 || static_cast<uint64_t>(file.size()) < requiredBytes) {
        errorMessage = "Файл пошкоджено або обрізано: недостатньо даних для зчитування всіх пікселів.";
        return false;
    }

    outWidth = static_cast<int>(infoHeader.biWidth);
    outHeight = static_cast<int>(absHeight);
    outTopDown = (infoHeader.biHeight < 0);
    return true;
}

bool WriteBmpHeaders(
    QFile &file,
    uint32_t width,
    uint32_t height,
    uint32_t rowStride,
    QString &errorMessage) {
    const uint64_t imageSize64 = static_cast<uint64_t>(rowStride) * static_cast<uint64_t>(height);
    const uint32_t bfOffBits = kFileHeaderSize + kMinInfoHeaderSize;
    const uint64_t totalSize64 = static_cast<uint64_t>(bfOffBits) + imageSize64;
    if (totalSize64 > std::numeric_limits<uint32_t>::max()) {
        errorMessage = "Розмір зображення перевищує максимально допустимий розмір формату BMP.";
        return false;
    }

    const uint32_t imageSize = static_cast<uint32_t>(imageSize64);
    const uint32_t bfSize = static_cast<uint32_t>(totalSize64);

    std::array<uint8_t, kFileHeaderSize> fileHeader{};
    WriteU16LE(&fileHeader[0], kBmpSignature);
    WriteU32LE(&fileHeader[2], bfSize);
    WriteU16LE(&fileHeader[6], 0);
    WriteU16LE(&fileHeader[8], 0);
    WriteU32LE(&fileHeader[10], bfOffBits);

    std::array<uint8_t, kMinInfoHeaderSize> infoHeader{};
    WriteU32LE(&infoHeader[0], kMinInfoHeaderSize);
    WriteI32LE(&infoHeader[4], static_cast<int32_t>(width));
    WriteI32LE(&infoHeader[8], static_cast<int32_t>(height));
    WriteU16LE(&infoHeader[12], 1);
    WriteU16LE(&infoHeader[14], 24);
    WriteU32LE(&infoHeader[16], kCompressionRgb);
    WriteU32LE(&infoHeader[20], imageSize);
    WriteI32LE(&infoHeader[24], kDefaultPelsPerMeter);
    WriteI32LE(&infoHeader[28], kDefaultPelsPerMeter);
    WriteU32LE(&infoHeader[32], 0);
    WriteU32LE(&infoHeader[36], 0);

    if (file.write(reinterpret_cast<const char *>(fileHeader.data()), kFileHeaderSize) !=
            static_cast<qint64>(kFileHeaderSize) ||
        file.write(reinterpret_cast<const char *>(infoHeader.data()), kMinInfoHeaderSize) !=
            static_cast<qint64>(kMinInfoHeaderSize)) {
        errorMessage = "Не вдалося записати заголовки BMP-файлу.";
        return false;
    }

    return true;
}

} // namespace

BmpImage::BmpImage(int width, int height) {
    if (width <= 0 || height <= 0) {
        return;
    }
    const uint64_t pixelCount = static_cast<uint64_t>(width) * static_cast<uint64_t>(height);
    if (pixelCount > static_cast<uint64_t>(std::numeric_limits<size_t>::max())) {
        return;
    }
    this->width = width;
    this->height = height;
    pixels.assign(static_cast<size_t>(pixelCount), RgbPixel{});
}

int BmpImage::Width() const {
    return width;
}

int BmpImage::Height() const {
    return height;
}

bool BmpImage::IsEmpty() const {
    return width <= 0 || height <= 0 || pixels.empty();
}

RgbPixel BmpImage::GetPixel(int x, int y) const {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        return RgbPixel{};
    }
    const size_t index = static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x);
    return pixels[index];
}

void BmpImage::SetPixel(int x, int y, RgbPixel pixel) {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        return;
    }
    const size_t index = static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x);
    pixels[index] = pixel;
}

QImage BmpImage::ToQImage() const {
    if (IsEmpty()) {
        return QImage();
    }

    QImage img(width, height, QImage::Format_RGB888);
    if (img.isNull()) {
        return QImage();
    }

    for (int y = 0; y < height; ++y) {
        uchar *line = img.scanLine(y);
        const size_t rowBase = static_cast<size_t>(y) * static_cast<size_t>(width);
        for (int x = 0; x < width; ++x) {
            const RgbPixel &px = pixels[rowBase + static_cast<size_t>(x)];
            const int offset = x * 3;
            line[offset + 0] = px.r;
            line[offset + 1] = px.g;
            line[offset + 2] = px.b;
        }
    }

    return img;
}

bool BmpFile::Load24BitBmp(const QString &filePath, BmpImage &outImage, QString &errorMessage) {
    errorMessage.clear();

    if (filePath.trimmed().isEmpty()) {
        errorMessage = "Не вказано шлях до BMP-файлу.";
        return false;
    }

    QFile file(filePath);
    if (!file.exists()) {
        errorMessage = QString("Файл не знайдено: \"%1\".").arg(filePath);
        return false;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        errorMessage = QString("Не вдалося відкрити файл \"%1\" для читання.").arg(filePath);
        return false;
    }

    BitmapFileHeader fileHeader;
    BitmapInfoHeader infoHeader;
    int width = 0;
    int height = 0;
    bool topDown = false;
    if (!ReadAndValidateHeaders(file, fileHeader, infoHeader, width, height, topDown, errorMessage)) {
        return false;
    }

    if (!file.seek(static_cast<qint64>(fileHeader.bfOffBits))) {
        errorMessage = "Не вдалося перейти до піксельних даних у BMP-файлі.";
        return false;
    }

    const qint64 rowStride = static_cast<qint64>(ComputeRowStride(width));
    std::vector<uint8_t> rowBuffer(static_cast<size_t>(rowStride));
    BmpImage tempImage(width, height);
    if (tempImage.IsEmpty()) {
        errorMessage = "Не вдалося виділити пам'ять для завантаження зображення.";
        return false;
    }

    for (int row = 0; row < height; ++row) {
        const qint64 bytesRead = file.read(reinterpret_cast<char *>(rowBuffer.data()), rowStride);
        if (bytesRead != rowStride) {
            errorMessage = "Файл пошкоджено або обрізано під час читання пікселів.";
            return false;
        }

        // У стандартному bottom-up BMP (biHeight > 0) перший рядок у файлі є нижнім рядком зображення
        const int targetY = topDown ? row : (height - 1 - row);
        for (int x = 0; x < width; ++x) {
            const size_t offset = static_cast<size_t>(x) * 3;
            const RgbPixel pixel{
                rowBuffer[offset + 2],
                rowBuffer[offset + 1],
                rowBuffer[offset + 0]
            };
            tempImage.SetPixel(x, targetY, pixel);
        }
    }

    outImage = std::move(tempImage);
    return true;
}

bool BmpFile::Save24BitBmp(const QString &filePath, const BmpImage &image, QString &errorMessage) {
    errorMessage.clear();

    if (image.IsEmpty()) {
        errorMessage = "Неможливо зберегти порожнє зображення.";
        return false;
    }

    if (filePath.trimmed().isEmpty()) {
        errorMessage = "Не вказано шлях для збереження BMP-файлу.";
        return false;
    }

    const int width = image.Width();
    const int height = image.Height();
    const uint64_t rowStride64 = ComputeRowStride(width);
    if (rowStride64 > std::numeric_limits<uint32_t>::max()) {
        errorMessage = "Ширина зображення занадто велика для формату BMP.";
        return false;
    }
    const uint32_t rowStride = static_cast<uint32_t>(rowStride64);

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        errorMessage = QString("Не вдалося відкрити або створити файл \"%1\" для запису.").arg(filePath);
        return false;
    }

    if (!WriteBmpHeaders(file, static_cast<uint32_t>(width), static_cast<uint32_t>(height), rowStride, errorMessage)) {
        return false;
    }

    // Буфер рядка заповнений нулями, щоб байти вирівнювання завжди містили 0
    std::vector<uint8_t> rowBuffer(rowStride, 0);
    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            const RgbPixel pixel = image.GetPixel(x, y);
            const size_t offset = static_cast<size_t>(x) * 3;
            rowBuffer[offset + 0] = pixel.b;
            rowBuffer[offset + 1] = pixel.g;
            rowBuffer[offset + 2] = pixel.r;
        }

        const qint64 written = file.write(
            reinterpret_cast<const char *>(rowBuffer.data()),
            static_cast<qint64>(rowStride));
        if (written != static_cast<qint64>(rowStride)) {
            errorMessage = QString("Помилка під час запису пікселів у файл \"%1\".").arg(filePath);
            return false;
        }
    }

    if (!file.flush() || file.error() != QFileDevice::NoError) {
        errorMessage = QString("Не вдалося завершити запис файлу \"%1\" на диск.").arg(filePath);
        return false;
    }

    return true;
}
