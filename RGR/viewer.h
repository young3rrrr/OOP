#ifndef VIEWER_H
#define VIEWER_H

#include "files.h"

#include <QScrollArea>
#include <QSize>

class QLabel;
class QResizeEvent;

// Віджет перегляду растрового зображення з автоматичними смугами прокручування
class ImageViewer : public QScrollArea {
    Q_OBJECT

public:
    explicit ImageViewer(QWidget *parent = nullptr);
    ~ImageViewer() override = default;

    // Встановлення та очищення поточного зображення
    void SetImage(const BmpImage &image);
    void ClearImage();

    bool HasImage() const;
    QSize ImageSize() const;

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void UpdateEmptyPlaceholderGeometry();

    QLabel *imageLabel = nullptr;
    bool hasImage = false;
    QSize currentImageSize;
};

#endif // VIEWER_H
