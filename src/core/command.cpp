#include "command.h"
#include <sstream>

namespace {
bool noMoreArgs(std::istringstream& ss) {
    std::string extra;
    return !(ss >> extra);
}
}  // namespace

std::unique_ptr<Command> CommandParser::parse(const std::string& line, std::string& error) {
    std::istringstream ss(line);
    std::string cmd;
    ss >> cmd;
    error.clear();

    if (cmd == "start") {
        std::string type;
        int size = 0;
        if (!(ss >> type >> size) || !noMoreArgs(ss)) {
            error = "用法：start <go|gomoku> <棋盘大小8-19>，例如 start go 9";
            return nullptr;
        }
        return std::make_unique<StartCommand>(type, size);
    }
    if (cmd == "place") {
        int r = 0, c = 0;
        if (!(ss >> r >> c) || !noMoreArgs(ss)) {
            error = "用法：place <行> <列>，行列从 1 开始，例如 place 3 4";
            return nullptr;
        }
        return std::make_unique<PlaceCommand>(r - 1, c - 1);
    }
    if (cmd == "save" || cmd == "load") {
        std::string file;
        if (!(ss >> file) || !noMoreArgs(ss)) {
            error = "用法：" + cmd + " <文件名>，例如 " + cmd + " game.sav";
            return nullptr;
        }
        if (cmd == "save") return std::make_unique<SaveCommand>(file);
        return std::make_unique<LoadCommand>(file);
    }

    std::unique_ptr<Command> simple;
    if (cmd == "restart") simple = std::make_unique<RestartCommand>();
    else if (cmd == "pass") simple = std::make_unique<PassCommand>();
    else if (cmd == "undo") simple = std::make_unique<UndoCommand>();
    else if (cmd == "resign") simple = std::make_unique<ResignCommand>();
    else {
        error = "未知指令：" + cmd + "（输入 help 查看所有指令）";
        return nullptr;
    }
    if (!noMoreArgs(ss)) {
        error = cmd + " 指令不需要参数";
        return nullptr;
    }
    return simple;
}
