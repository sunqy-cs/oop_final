#pragma once
#include <QDialog>
#include <memory>
#include "../src/core/replay_session.h"

class BoardWidget;
class QLabel;
class QSlider;
class QTimer;

// 录像回放窗口：复用棋盘的只读绘制，按帧查看双方每一步的行棋过程
class ReplayWindow : public QDialog {
    Q_OBJECT
public:
    explicit ReplayWindow(const QString& file, QWidget* parent = nullptr);

private slots:
    void goTo(int index);
    void step(int delta);
    void toggleAutoPlay();

private:
    std::unique_ptr<ReplaySession> rp_;
    BoardWidget* board_ = nullptr;
    QSlider* slider_ = nullptr;
    QLabel* label_ = nullptr;
    QLabel* message_ = nullptr;
    QTimer* timer_ = nullptr;

    void refresh(const std::string& message);
};
