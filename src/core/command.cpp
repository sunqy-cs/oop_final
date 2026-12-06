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
        std::string type, black, white;
        int size = 0;
        if (!(ss >> type >> size)) {
            error = "用法：start <go|gomoku|othello> <棋盘大小8-19> [黑方] [白方]，"
                    "黑/白方可选 human/ai1/ai2，例如 start othello 8 human ai2";
            return nullptr;
        }
        ss >> black >> white;
        if (!noMoreArgs(ss)) {
            error = "start 的参数太多，用法：start <棋类> <大小> [黑方] [白方]";
            return nullptr;
        }
        auto valid = [](const std::string& s) { return s.empty() || s == "human" || s == "ai1" || s == "ai2"; };
        if (!valid(black) || !valid(white)) {
            error = "对弈方只能是 human（玩家）、ai1（一级 AI）或 ai2（二级 AI）";
            return nullptr;
        }
        return std::make_unique<StartCommand>(type, size, black, white);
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
