#include "qt_ui_builder.h"
#include <QGridLayout>
#include <QGroupBox>

QtUIBuilder::QtUIBuilder() {
    v_.root = new QWidget;
    main_ = new QHBoxLayout(v_.root);
    side_ = new QVBoxLayout;
    side_->setSpacing(10);
}

QPushButton* QtUIBuilder::button(const QString& text) {
    auto b = new QPushButton(text);
    b->setMinimumHeight(34);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

void QtUIBuilder::buildHeader() {
    v_.header = new QLabel("棋类对战平台");
    v_.header->setStyleSheet("font-size:22px; font-weight:bold; color:#5a3b1a;");
    side_->addWidget(v_.header);
}

void QtUIBuilder::buildBoard() {
    v_.board = new BoardWidget;
    main_->addWidget(v_.board, 1);
}

void QtUIBuilder::buildStatus() {
    v_.status = new QLabel;
    v_.status->setStyleSheet("font-size:15px; background:#fff8ec; border:1px solid #d9c3a0; border-radius:6px; padding:8px;");
    v_.status->setWordWrap(true);
    side_->addWidget(v_.status);
}

void QtUIBuilder::buildMessage() {
    v_.message = new QLabel;
    v_.message->setWordWrap(true);
    v_.message->setMinimumHeight(48);
    side_->addWidget(v_.message);
}

void QtUIBuilder::buildHint() {
    v_.hint = new QLabel;
    v_.hint->setWordWrap(true);
    v_.hint->setStyleSheet("font-size:13px; color:#444; background:#f3f6fa; border:1px dashed #9ab; border-radius:6px; padding:8px;");
    side_->addWidget(v_.hint);
}

void QtUIBuilder::buildControls() {
    auto newGame = new QGroupBox("新游戏");
    auto g = new QGridLayout(newGame);
    v_.typeBox = new QComboBox;
    v_.typeBox->addItem("围棋", "go");
    v_.typeBox->addItem("五子棋", "gomoku");
    v_.sizeBox = new QSpinBox;
    v_.sizeBox->setRange(8, 19);
    v_.sizeBox->setValue(9);
    v_.sizeBox->setSuffix(" 路");
    v_.start = button("开始");
    g->addWidget(new QLabel("棋类"), 0, 0);
    g->addWidget(v_.typeBox, 0, 1);
    g->addWidget(new QLabel("大小"), 1, 0);
    g->addWidget(v_.sizeBox, 1, 1);
    g->addWidget(v_.start, 2, 0, 1, 2);
    side_->insertWidget(1, newGame);

    auto ops = new QGroupBox("对局操作");
    auto o = new QGridLayout(ops);
    v_.pass = button("虚着");
    v_.undo = button("悔棋");
    v_.resign = button("认输");
    v_.restart = button("重新开始");
    v_.save = button("保存局面");
    v_.load = button("读取存档");
    v_.toggleHint = button("隐藏提示");
    o->addWidget(v_.pass, 0, 0);
    o->addWidget(v_.undo, 0, 1);
    o->addWidget(v_.resign, 1, 0);
    o->addWidget(v_.restart, 1, 1);
    o->addWidget(v_.save, 2, 0);
    o->addWidget(v_.load, 2, 1);
    o->addWidget(v_.toggleHint, 3, 0, 1, 2);
    side_->insertWidget(2, ops);
    side_->addStretch();
}

GuiView QtUIBuilder::result() {
    auto panel = new QWidget;
    panel->setLayout(side_);
    panel->setFixedWidth(300);
    main_->addWidget(panel);
    return v_;
}
