#include "replay_session.h"
#include <fstream>
#include "game_factory.h"

Result ReplaySession::open(const std::string& file) {
    std::ifstream in(file);
    if (!in) return {false, "无法打开录像文件 " + file};
    Recording rec;
    if (!rec.readFrom(in)) return {false, file + " 不是合法的录像文件"};
    const GameMemento& first = rec.frames.front();
    if (!GameFactory::hasType(first.gameType)) return {false, "录像中的棋类 " + first.gameType + " 不受支持"};

    auto g = GameFactory::create(first.gameType, first.boardSize);
    if (!g) return {false, "无法创建录像对应的棋盘"};
    rec_ = std::move(rec);
    game_ = std::move(g);
    index_ = 0;
    return seek(0);
}

Result ReplaySession::seek(int index) {
    if (!game_ || rec_.frames.empty()) return {false, "还没有打开录像"};
    if (index < 0 || index >= rec_.frameCount()) return {false, "回放帧号超出范围"};
    std::string err = game_->restore(rec_.frames[index]);
    if (!err.empty()) return {false, "回放失败：" + err};
    index_ = index;
    return {true, "第 " + std::to_string(index_ + 1) + " / " + std::to_string(rec_.frameCount()) + " 帧"};
}

Result ReplaySession::next() {
    if (index_ + 1 >= rec_.frameCount()) return {false, "已经是最后一帧"};
    return seek(index_ + 1);
}

Result ReplaySession::prev() {
    if (index_ <= 0) return {false, "已经是第一帧"};
    return seek(index_ - 1);
}

std::string ReplaySession::title() const {
    if (!game_) return "回放";
    std::string n = std::to_string(game_->size());
    return game_->displayName() + " " + n + "×" + n + "  黑：" + rec_.blackName + "  白：" + rec_.whiteName;
}
