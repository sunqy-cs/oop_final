#pragma once
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
#include "../src/ui/ui_builder.h"
#include "board_widget.h"

// 建造出来的图形界面：各部件的指针，供 MainWindow 连接信号和刷新显示
struct GuiView {
    QWidget* root = nullptr;
    QLabel* header = nullptr;
    BoardWidget* board = nullptr;
    QLabel* status = nullptr;
    QLabel* message = nullptr;
    QLabel* hint = nullptr;
    QComboBox* typeBox = nullptr;
    QSpinBox* sizeBox = nullptr;
    QComboBox *blackBox = nullptr, *whiteBox = nullptr;
    QPushButton *loginBlack = nullptr, *loginWhite = nullptr;
    QPushButton *start = nullptr, *restart = nullptr, *pass = nullptr, *undo = nullptr, *resign = nullptr,
                *save = nullptr, *load = nullptr, *replay = nullptr, *toggleHint = nullptr;
    QPushButton *hostBtn = nullptr, *joinBtn = nullptr, *disconnectBtn = nullptr;
    QLabel* netLabel = nullptr;
};

class QtUIBuilder : public UIBuilder {
public:
    QtUIBuilder();
    void buildHeader() override;
    void buildBoard() override;
    void buildStatus() override;
    void buildMessage() override;
    void buildHint() override;
    void buildControls() override;
    GuiView result();

private:
    GuiView v_;
    QVBoxLayout* side_;  // 右侧信息栏，棋盘放在左侧
    QHBoxLayout* main_;
    QPushButton* button(const QString& text);
};
