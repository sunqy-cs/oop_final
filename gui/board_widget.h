#pragma once
#include <QPoint>
#include <QWidget>

class Game;

// 只负责把棋局画出来、把鼠标点击换算成格子坐标，不包含任何规则
class BoardWidget : public QWidget {
    Q_OBJECT
public:
    explicit BoardWidget(QWidget* parent = nullptr);
    void setGame(const Game* g);
    QPoint cellCenter(int r, int c) const;  // 格子中心的控件坐标（演示脚本也会用到）

signals:
    void cellClicked(int row, int col);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void leaveEvent(QEvent*) override;
    QSize sizeHint() const override { return {640, 640}; }

private:
    const Game* game_ = nullptr;
    int hoverR_ = -1, hoverC_ = -1;

    double cell() const;
    QPointF origin() const;
    bool cellAt(QPointF p, int& r, int& c) const;
};
