#pragma once
#include <memory>
#include <string>
#include "game.h"

struct Result {
    bool ok;
    std::string message;
};

// 平台后端入口：客户端只和它打交道，用同一套接口对待所有棋类。
// 负责对局生命周期、悔棋次数限制、存档读档；具体规则交给 Game。
class GameSession {
public:
    static constexpr int kUndoLimit = 3;  // 每方每局可悔棋次数

    Result start(const std::string& type, int size);
    Result restart();
    Result place(int row, int col);  // 0 起始坐标
    Result pass();
    Result undo();
    Result resign();
    Result save(const std::string& file) const;
    Result load(const std::string& file);

    const Game* game() const { return game_.get(); }
    bool inProgress() const { return game_ && !game_->isOver(); }
    int undoLeft(Stone s) const { return undoLeft_[s]; }
    std::string outcome() const;  // 结束时的胜负描述

private:
    std::unique_ptr<Game> game_;
    int undoLeft_[3] = {0, kUndoLimit, kUndoLimit};

    Result needGame() const { return {false, "还没有开始游戏，请先使用 start 开始"}; }
    Result afterMove(const std::string& what) const;
    // 类型和大小都相同时复用已有对象，避免重复创建
    bool prepare(const std::string& type, int size);
};
