#pragma once
#include <iostream>
#include <memory>
#include "../core/session.h"
#include "console_ui.h"

// 命令行客户端：读取指令 → 交给后端执行 → 把结果反馈给用户。
// 自己只处理界面相关的指令（hint/help/show/exit）。
class ConsoleClient {
public:
    ConsoleClient(std::istream& in, std::ostream& out);
    void run();
    void welcome();
    bool handle(const std::string& line);  // 返回 false 表示退出

private:
    std::istream& in_;
    std::ostream& out_;
    GameSession session_;
    std::unique_ptr<ConsoleUI> ui_;
    bool showHint_ = true;

    void show(const std::string& message);
    void printHelp();
};
