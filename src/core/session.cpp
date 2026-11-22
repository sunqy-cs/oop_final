#include "session.h"
#include <cstdio>
#include <fstream>
#include "game_factory.h"

namespace {
std::string pos(int r, int c) { return "(" + std::to_string(r + 1) + ", " + std::to_string(c + 1) + ")"; }

std::string fmt(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, v == static_cast<int>(v) ? "%.0f" : "%.1f", v);
    return buf;
}
}  // namespace

bool GameSession::prepare(const std::string& type, int size) {
    if (game_ && game_->type() == type && game_->size() == size) {
        game_->reset();
    } else {
        auto g = GameFactory::create(type, size);
        if (!g) return false;
        game_ = std::move(g);
    }
    undoLeft_[BLACK] = undoLeft_[WHITE] = kUndoLimit;
    return true;
}

Result GameSession::start(const std::string& type, int size) {
    if (inProgress()) return {false, "对局进行中，不能开始新游戏（可用 restart 重新开始，或先 resign 认输）"};
    if (!GameFactory::hasType(type)) return {false, "未知的棋类：" + type + "（可选 go 围棋 / gomoku 五子棋）"};
    if (size < GameFactory::kMinSize || size > GameFactory::kMaxSize)
        return {false, "棋盘大小必须在 8 到 19 之间，当前为 " + std::to_string(size)};
    prepare(type, size);
    std::string n = std::to_string(size);
    return {true, "新游戏开始：" + game_->displayName() + " " + n + "×" + n + "，黑棋先行"};
}

Result GameSession::restart() {
    if (!game_) return needGame();
    prepare(game_->type(), game_->size());
    return {true, "已重新开始本局，黑棋先行"};
}

std::string GameSession::outcome() const {
    if (!game_ || !game_->isOver()) return "";
    Stone w = game_->winner();
    if (game_->resigned()) return "游戏结束：" + stoneName(opponentOf(w)) + "认输，" + stoneName(w) + "获胜";
    std::string detail;
    if (game_->decidedByScore()) {
        auto [bs, ws] = game_->score();
        detail = "（" + game_->scoreLabel() + "  黑 " + fmt(bs) + " : 白 " + fmt(ws) + "）";
    }
    if (w == EMPTY) return "游戏结束：棋盘已下满，平局" + detail;
    return "游戏结束：" + stoneName(w) + "获胜" + detail;
}

Result GameSession::afterMove(const std::string& what) const {
    return {true, game_->isOver() ? what + "。" + outcome() : what};
}

Result GameSession::place(int row, int col) {
    if (!game_) return needGame();
    Stone mover = game_->current();
    std::string err = game_->place(row, col);
    if (!err.empty()) return {false, "落子失败：" + err};
    return afterMove(stoneName(mover) + "落子 " + pos(row, col));
}

Result GameSession::pass() {
    if (!game_) return needGame();
    Stone mover = game_->current();
    std::string err = game_->pass();
    if (!err.empty()) return {false, "虚着失败：" + err};
    return afterMove(stoneName(mover) + "虚着（不落子）");
}

Result GameSession::undo() {
    if (!game_) return needGame();
    if (!game_->canUndo()) return {false, "悔棋失败：没有可以悔的棋"};
    Stone who = game_->lastActor();
    if (undoLeft_[who] <= 0)
        return {false, "悔棋失败：" + stoneName(who) + "本局的 " + std::to_string(kUndoLimit) + " 次悔棋机会已用完"};
    game_->undo();
    undoLeft_[who]--;
    return {true, stoneName(who) + "悔棋一步，剩余悔棋次数 " + std::to_string(undoLeft_[who])};
}

Result GameSession::resign() {
    if (!game_) return needGame();
    Stone loser = game_->current();
    std::string err = game_->resign();
    if (!err.empty()) return {false, "认输失败：" + err};
    return {true, stoneName(loser) + "投子认负，" + stoneName(opponentOf(loser)) + "获胜"};
}

Result GameSession::save(const std::string& file) const {
    if (!game_) return needGame();
    std::ofstream out(file);
    if (!out) return {false, "保存失败：无法写入文件 " + file};
    game_->makeMemento().writeTo(out);
    if (!out) return {false, "保存失败：写入 " + file + " 时出错"};
    return {true, "局面已保存到 " + file};
}

Result GameSession::load(const std::string& file) {
    std::ifstream in(file);
    if (!in) return {false, "读取失败：无法打开文件 " + file};
    GameMemento m;
    if (!m.readFrom(in)) return {false, "读取失败：" + file + " 不是合法的存档"};
    if (!GameFactory::hasType(m.gameType)) return {false, "读取失败：不支持的棋类 " + m.gameType};
    prepare(m.gameType, m.boardSize);
    std::string err = game_->restore(m);
    if (!err.empty()) return {false, "读取失败：" + err};
    std::string n = std::to_string(m.boardSize);
    return {true, "已读取存档 " + file + "：" + game_->displayName() + " " + n + "×" + n + "，轮到" +
                      stoneName(game_->current())};
}
