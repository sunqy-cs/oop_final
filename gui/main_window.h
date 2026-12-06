#pragma once
#include <QMainWindow>
#include <string>
#include "../src/core/account.h"
#include "../src/core/session.h"
#include "network.h"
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
    AccountStore accounts_{"accounts.txt"};
    GuiView v_;
    std::string seats_[3];  // 黑白双方已登录的账号名
    NetworkClient* net_ = nullptr;
    Stone localColor_ = EMPTY;  // 联机时本地执子颜色
    bool applyingRemote_ = false;
    bool hintOn_ = true;

    void run(const Command& cmd, const std::string& wire = "");
    void refresh();
    void showMessage(const Result& r);
    QString hintText() const;
    void applyPlayers();
    void onLogin(Stone side);
    void scheduleAI();
    void aiStep();
    void onHost();
    void onJoin();
    void onDisconnect();
    bool myTurn() const;

private slots:
    void onCell(int r, int c);
    void onStart();
    void onSave();
    void onLoad();
    void onReplay();
    void onToggleHint();
    void onTypeChanged();
};
