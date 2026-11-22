#include "board_widget.h"
#include <QMouseEvent>
#include <QPainter>
#include <cmath>
#include "../src/core/game.h"
#include "stone_pixmaps.h"

BoardWidget::BoardWidget(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setMinimumSize(420, 420);
}

void BoardWidget::setGame(const Game* g) {
    game_ = g;
    update();
}

double BoardWidget::cell() const {
    int n = game_ ? game_->size() : 9;
    return std::min(width(), height()) / double(n + 1);
}

QPointF BoardWidget::origin() const {
    int n = game_ ? game_->size() : 9;
    double side = cell() * (n - 1);
    return {(width() - side) / 2, (height() - side) / 2};
}

QPoint BoardWidget::cellCenter(int r, int c) const {
    QPointF o = origin();
    return QPointF(o.x() + c * cell(), o.y() + r * cell()).toPoint();
}

bool BoardWidget::cellAt(QPointF p, int& r, int& c) const {
    if (!game_) return false;
    QPointF o = origin();
    c = int(std::lround((p.x() - o.x()) / cell()));
    r = int(std::lround((p.y() - o.y()) / cell()));
    return r >= 0 && c >= 0 && r < game_->size() && c < game_->size();
}

void BoardWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    static const QPixmap wood(":/assets/board_wood.png");
    p.drawPixmap(rect(), wood);
    if (!game_) {
        p.setPen(QColor(90, 60, 30));
        p.setFont(QFont(font().family(), 20));
        p.drawText(rect(), Qt::AlignCenter, "请选择棋类和大小后点击“开始”");
        return;
    }

    int n = game_->size();
    double s = cell();
    QPointF o = origin();
    p.setPen(QPen(QColor(60, 40, 20), 1.2));
    for (int i = 0; i < n; i++) {
        p.drawLine(QPointF(o.x(), o.y() + i * s), QPointF(o.x() + (n - 1) * s, o.y() + i * s));
        p.drawLine(QPointF(o.x() + i * s, o.y()), QPointF(o.x() + i * s, o.y() + (n - 1) * s));
    }
    // 星位
    p.setBrush(QColor(60, 40, 20));
    int e = n >= 13 ? 3 : 2;
    for (int r : {e, n / 2, n - 1 - e})
        for (int c : {e, n / 2, n - 1 - e})
            if (n % 2 == 1 || (r != n / 2 && c != n / 2)) p.drawEllipse(QPointF(o.x() + c * s, o.y() + r * s), 3, 3);
    // 坐标
    p.setFont(QFont(font().family(), std::max(8, int(s * 0.28))));
    for (int i = 0; i < n; i++) {
        QString t = QString::number(i + 1);
        p.drawText(QRectF(o.x() + i * s - s / 2, o.y() - s, s, s * 0.6), Qt::AlignCenter, t);
        p.drawText(QRectF(o.x() - s, o.y() + i * s - s / 2, s * 0.6, s), Qt::AlignCenter, t);
    }

    int d = int(s * 0.92);
    const Board& b = game_->board();
    for (int r = 0; r < n; r++)
        for (int c = 0; c < n; c++)
            if (b.get(r, c) != EMPTY)
                p.drawPixmap(QPointF(o.x() + c * s - d / 2.0, o.y() + r * s - d / 2.0), StonePixmaps::get(b.get(r, c), d));

    if (game_->lastRow() >= 0) {
        Stone ls = b.get(game_->lastRow(), game_->lastCol());
        p.setBrush(ls == BLACK ? Qt::white : QColor(20, 20, 20));
        p.setPen(Qt::NoPen);
        p.drawEllipse(QPointF(o.x() + game_->lastCol() * s, o.y() + game_->lastRow() * s), s * 0.12, s * 0.12);
    }

    if (!game_->isOver() && hoverR_ >= 0 && b.get(hoverR_, hoverC_) == EMPTY) {
        p.setOpacity(0.45);
        p.drawPixmap(QPointF(o.x() + hoverC_ * s - d / 2.0, o.y() + hoverR_ * s - d / 2.0),
                     StonePixmaps::get(game_->current(), d));
        p.setOpacity(1);
    }

    if (game_->isOver()) {
        QString text = game_->winner() == EMPTY ? "平  局" : QString::fromStdString(stoneName(game_->winner())) + " 获胜";
        QRectF banner(0, height() / 2.0 - 40, width(), 80);
        p.fillRect(banner, QColor(0, 0, 0, 150));
        p.setPen(Qt::white);
        p.setFont(QFont(font().family(), 30, QFont::Bold));
        p.drawText(banner, Qt::AlignCenter, text);
    }
}

void BoardWidget::mousePressEvent(QMouseEvent* e) {
    int r, c;
    if (e->button() == Qt::LeftButton && cellAt(e->pos(), r, c)) emit cellClicked(r, c);
}

void BoardWidget::mouseMoveEvent(QMouseEvent* e) {
    int r = -1, c = -1;
    if (!cellAt(e->pos(), r, c)) r = c = -1;
    if (r != hoverR_ || c != hoverC_) {
        hoverR_ = r;
        hoverC_ = c;
        update();
    }
}

void BoardWidget::leaveEvent(QEvent*) {
    hoverR_ = hoverC_ = -1;
    update();
}
