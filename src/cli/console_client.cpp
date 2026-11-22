#include "console_client.h"
#include <sstream>
#include "../core/command.h"

ConsoleClient::ConsoleClient(std::istream& in, std::ostream& out) : in_(in), out_(out) {
    ConsoleUIBuilder builder;
    UIDirector::construct(builder);
    ui_ = builder.result();
}

void ConsoleClient::show(const std::string& message) { ui_->display(out_, {session_, message, showHint_}); }

void ConsoleClient::printHelp() {
    out_ << "全部指令：\n"
            "  start <go|gomoku> <大小>  开始新游戏（围棋 go / 五子棋 gomoku，大小 8~19）\n"
            "  restart                   重新开始本局\n"
            "  place <行> <列>           落子，行列从 1 开始\n"
            "  pass                      虚着（仅围棋）\n"
            "  undo                      悔棋一步（每方每局最多 "
         << GameSession::kUndoLimit
         << " 次）\n"
            "  resign                    投子认负\n"
            "  save <文件>               保存局面\n"
            "  load <文件>               读取存档\n"
            "  hint                      隐藏/显示操作提示\n"
            "  show                      重新显示棋盘\n"
            "  help                      显示本帮助\n"
            "  exit                      退出\n";
}

bool ConsoleClient::handle(const std::string& raw) {
    std::istringstream ss(raw);
    std::string cmd;
    if (!(ss >> cmd)) return true;
    if (cmd == "exit" || cmd == "quit") {
        out_ << "再见！\n";
        return false;
    }
    if (cmd == "help") {
        printHelp();
        return true;
    }
    if (cmd == "hint") {
        showHint_ = !showHint_;
        show(showHint_ ? "已显示操作提示" : "已隐藏操作提示");
        return true;
    }
    if (cmd == "show") {
        show("");
        return true;
    }

    std::string error;
    auto command = CommandParser::parse(raw, error);
    if (!command) {
        out_ << "[错误] " << error << "\n";
        return true;
    }
    Result r = command->execute(session_);
    if (r.ok && command->changesBoard()) show(r.message);
    else out_ << (r.ok ? "[反馈] " : "[错误] ") << r.message << "\n";
    return true;
}

void ConsoleClient::welcome() { show("欢迎！输入 start go 9 开始一局围棋，或 start gomoku 15 开始五子棋"); }

void ConsoleClient::run() {
    welcome();
    std::string line;
    while (true) {
        out_ << "> " << std::flush;
        if (!std::getline(in_, line)) break;
        if (!handle(line)) break;
    }
}
