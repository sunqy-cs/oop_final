#pragma once
#include <memory>
#include <string>
#include "session.h"

// 命令模式：每个用户操作封装成一个对象，接收者是 GameSession。
// 命令行客户端由 CommandParser 从文本生成命令，图形界面由按钮/鼠标直接生成，两者共用同一套命令。
class Command {
public:
    virtual ~Command() = default;
    virtual Result execute(GameSession& s) const = 0;
    virtual bool changesBoard() const { return true; }  // 成功后客户端是否需要重绘棋盘
};

class StartCommand : public Command {
    std::string type_, black_, white_;
    int size_;
public:
    // 黑/白方规格留空表示沿用已设置的玩家（图形界面先登录再开始）
    StartCommand(std::string type, int size, std::string black = "", std::string white = "")
        : type_(std::move(type)), black_(std::move(black)), white_(std::move(white)), size_(size) {}
    Result execute(GameSession& s) const override { return s.start(type_, size_, black_, white_); }
};

class RestartCommand : public Command {
public:
    Result execute(GameSession& s) const override { return s.restart(); }
};

class PlaceCommand : public Command {
    int row_, col_;
public:
    PlaceCommand(int row, int col) : row_(row), col_(col) {}
    Result execute(GameSession& s) const override { return s.place(row_, col_); }
};

class PassCommand : public Command {
public:
    Result execute(GameSession& s) const override { return s.pass(); }
};

class UndoCommand : public Command {
public:
    Result execute(GameSession& s) const override { return s.undo(); }
};

class ResignCommand : public Command {
public:
    Result execute(GameSession& s) const override { return s.resign(); }
};

class SaveCommand : public Command {
    std::string file_;
public:
    explicit SaveCommand(std::string file) : file_(std::move(file)) {}
    Result execute(GameSession& s) const override { return s.save(file_); }
    bool changesBoard() const override { return false; }
};

class LoadCommand : public Command {
    std::string file_;
public:
    explicit LoadCommand(std::string file) : file_(std::move(file)) {}
    Result execute(GameSession& s) const override { return s.load(file_); }
};

// 把一行文本翻译成命令；只检查格式，规则是否允许由后端判断
class CommandParser {
public:
    // 失败时返回 nullptr，并在 error 中给出原因
    static std::unique_ptr<Command> parse(const std::string& line, std::string& error);
};
