#pragma once
#include <QHash>
#include <QPixmap>
#include "../src/core/stone.h"

// 享元模式（图形版）：同一颜色、同一尺寸的棋子图片只缩放一次，所有格子共享
class StonePixmaps {
public:
    static const QPixmap& get(Stone s, int diameter) {
        static QHash<quint64, QPixmap> cache;
        quint64 key = (quint64(s) << 32) | quint64(diameter);
        auto it = cache.find(key);
        if (it == cache.end()) {
            QPixmap src(s == BLACK ? ":/assets/stone_black.png" : ":/assets/stone_white.png");
            it = cache.insert(key, src.scaled(diameter, diameter, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
        return *it;
    }
};
