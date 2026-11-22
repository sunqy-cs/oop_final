#pragma once
#include <QMainWindow>
#include "../src/core/session.h"
#include "qt_ui_builder.h"

class Command;

// 图形客户端：把控件事件翻译成命令交给后端执行，再根据后端状态刷新显示。
// 规则判断全部在 GameSession/Game 中，这里不做任何棋类相关的判断。
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow();
    const GuiView& view() const { return v_; }
    void saveTo(const QString& file);
    void loadFrom(const QString& file);

private:
    GameSession session_;
    GuiView v_;
    bool hintOn_ = true;

    void run(const Command& cmd);
    void refresh();
    void showMessage(const Result& r);
    QString hintText() const;

private slots:
    void onCell(int r, int c);
    void onStart();
    void onSave();
    void onLoad();
    void onToggleHint();
};
