#pragma once
#include <memory>
#include <string>
#include "game.h"
#include "recording.h"
#include "result.h"

// 回放模式：加载一份录像，把其中的局面快照依次交给 Game::restore 播放。
// 只读，不参与对局，也不改动画像。
class ReplaySession {
public:
    Result open(const std::string& file);
    Result seek(int index);   // 跳到第 index 帧（0 为开局）
    Result next();
    Result prev();

    const Game* game() const { return game_.get(); }
    const Recording& recording() const { return rec_; }
    int index() const { return index_; }
    int frameCount() const { return rec_.frameCount(); }
    std::string title() const;

private:
    Recording rec_;
    std::unique_ptr<Game> game_;
    int index_ = 0;
};
