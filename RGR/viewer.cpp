#include "viewer.h"

#include <QLabel>
#include <QPixmap>
#include <QResizeEvent>

namespace {

const char *kEmptyViewerPrompt =
    "Відкрийте зображення формату BMP (24 біти)\n"
    "через меню «Файл → Відкрити...»";

} // namespace

ImageViewer::ImageViewer(QWidget *parent)
    : QScrollArea(parent),
      imageLabel(new QLabel(this)) {
    // Налаштування автоматичних смуг прокручування та центрування зображення меншого розміру
    setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setWidgetResizable(false);
    setAlignment(Qt::AlignCenter);

    // Нульові відступи всередині QLabel для точного відображення 1:1 у пікселях
    imageLabel->setContentsMargins(0, 0, 0, 0);
    imageLabel->setFrameShape(QFrame::NoFrame);
    imageLabel->setLineWidth(0);
    imageLabel->setAlignment(Qt::AlignCenter);
    imageLabel->setWordWrap(true);

    setWidget(imageLabel);
    ClearImage();
}

void ImageViewer::SetImage(const BmpImage &image) {
    const QImage qimg = image.ToQImage();
    if (qimg.isNull()) {
        ClearImage();
        return;
    }

    hasImage = true;
    currentImageSize = qimg.size();

    imageLabel->setWordWrap(false);
    imageLabel->setText(QString());
    imageLabel->setPixmap(QPixmap::fromImage(qimg));

    // Точний фіксований розмір змушує QScrollArea показувати скролбари при перевищенні viewport
    imageLabel->setFixedSize(currentImageSize);
}

void ImageViewer::ClearImage() {
    hasImage = false;
    currentImageSize = QSize();

    imageLabel->setPixmap(QPixmap());
    imageLabel->setWordWrap(true);
    imageLabel->setText(QString::fromUtf8(kEmptyViewerPrompt));

    UpdateEmptyPlaceholderGeometry();
}

bool ImageViewer::HasImage() const {
    return hasImage;
}

QSize ImageViewer::ImageSize() const {
    return currentImageSize;
}

void ImageViewer::resizeEvent(QResizeEvent *event) {
    QScrollArea::resizeEvent(event);

    if (hasImage) {
        if (imageLabel->size() != currentImageSize) {
            imageLabel->setFixedSize(currentImageSize);
        }
    } else {
        UpdateEmptyPlaceholderGeometry();
    }
}

void ImageViewer::UpdateEmptyPlaceholderGeometry() {
    imageLabel->setMinimumSize(0, 0);
    imageLabel->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);

    const QSize vpSize = viewport() ? viewport()->size() : QSize();
    if (vpSize.width() > 0 && vpSize.height() > 0) {
        imageLabel->setFixedSize(vpSize);
    } else {
        imageLabel->adjustSize();
    }
}
