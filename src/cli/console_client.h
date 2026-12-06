#pragma once
#include <iostream>
#include <memory>
#include <sstream>
#include "../core/account.h"
#include "../core/replay_session.h"
#include "../core/session.h"
#include "console_ui.h"

// 命令行客户端：读取指令 → 交给后端执行 → 把结果反馈给用户。
// 自己只处理界面相关的指令（hint/help/show/exit）、账号指令和回放指令。
class ConsoleClient {
public:
    ConsoleClient(std::istream& in, std::ostream& out, std::string accountFile = "accounts.txt");
    void run();
    void welcome();
    bool handle(const std::string& line);  // 返回 false 表示退出

private:
    std::istream& in_;
    std::ostream& out_;
    GameSession session_;
    AccountStore accounts_;
    std::unique_ptr<ReplaySession> replay_;
    std::unique_ptr<ConsoleUI> ui_;
    bool showHint_ = true;

    void show(const std::string& message);
    void showReplay(const std::string& message);
    void printHelp();
    bool handleAccount(const std::string& cmd, std::istringstream& ss);
    bool handleReplay(const std::string& cmd, std::istringstream& ss);
    void playAITurns();  // 轮到 AI 时自动落子，直到轮到玩家或对局结束
};
