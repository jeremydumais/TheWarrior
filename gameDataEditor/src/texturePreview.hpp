#pragma once

#include <QImage>

namespace gamedataeditor {

inline QRect firstVisibleTile(const QImage &image, int tileWidth, int tileHeight) {
    if (tileWidth <= 0 || tileHeight <= 0) {
        return image.rect();
    }
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            if (qAlpha(image.pixel(x, y)) != 0) {
                return QRect(x - x % tileWidth, y - y % tileHeight, tileWidth, tileHeight)
                    .intersected(image.rect());
            }
        }
    }
    return image.rect();
}

}  // namespace gamedataeditor
