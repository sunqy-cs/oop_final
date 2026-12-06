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

std::string PlayerInfo::label() const {
    if (kind == PlayerKind::AI && ai) return ai->name();
    if (!name.empty()) return name;
    return "游客";
}

bool GameSession::prepare(const std::string& type, int size) {
    if (game_ && game_->type() == type && game_->size() == size) {
        game_->reset();
    } else {
        auto g = GameFactory::create(type, size);
        if (!g) return false;
        game_ = std::move(g);
    }
    undoLeft_[BLACK] = undoLeft_[WHITE] = kUndoLimit;
    statsRecorded_ = false;
    return true;
}

PlayerInfo GameSession::resolvePlayer(const std::string& spec) const {
    PlayerInfo p;
    if (spec == "ai1" || spec == "ai2") {
        p.kind = PlayerKind::AI;
        p.ai = makeAI(spec == "ai1" ? 1 : 2);
    } else if (spec == "human") {
        if (!loggedUser_.empty()) {
            p.kind = PlayerKind::Account;
            p.name = loggedUser_;
        }
    }
    return p;
}

std::string GameSession::playerLabel(Stone s) const {
    const PlayerInfo& p = players_[s];
    std::string label = p.label();
    if (p.kind == PlayerKind::Account && accounts_) {
        if (const Account* a = accounts_->find(p.name))
            label += "（胜 " + std::to_string(a->wins) + "/" + std::to_string(a->games) + "）";
    }
    return label;
}

Result GameSession::start(const std::string& type, int size, const std::string& blackSpec,
                          const std::string& whiteSpec) {
    if (inProgress()) return {false, "对局进行中，不能开始新游戏（可用 restart 重新开始，或先 resign 认输）"};
    if (!GameFactory::hasType(type)) return {false, "未知的棋类：" + type + "（可选 go 围棋 / gomoku 五子棋 / othello 黑白棋）"};
    if (size < GameFactory::kMinSize || size > GameFactory::kMaxSize)
        return {false, "棋盘大小必须在 8 到 19 之间，当前为 " + std::to_string(size)};
    if (!blackSpec.empty()) players_[BLACK] = resolvePlayer(blackSpec);
    if (!whiteSpec.empty()) players_[WHITE] = resolvePlayer(whiteSpec);
    prepare(type, size);
    frames_.clear();
    frames_.push_back(game_->makeMemento());
    std::string n = std::to_string(size);
    return {true, "新游戏开始：" + game_->displayName() + " " + n + "×" + n + "，黑棋先行"};
}

Result GameSession::restart() {
    if (!game_) return needGame();
    prepare(game_->type(), game_->size());
    frames_.clear();
    frames_.push_back(game_->makeMemento());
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

Result GameSession::afterMove(const std::string& what) {
    frames_.push_back(game_->makeMemento());
    std::string note = game_->takeNotice();
    if (game_->isOver()) recordStats();
    std::string msg = what;
    if (!note.empty()) msg += "（" + note + "）";
    if (game_->isOver()) msg += "。" + outcome();
    return {true, msg};
}

void GameSession::recordStats() {
    if (statsRecorded_) return;
    statsRecorded_ = true;
    if (!accounts_) return;
    Stone w = game_->winner();
    for (Stone s : {BLACK, WHITE}) {
        if (players_[s].kind != PlayerKind::Account || players_[s].name.empty()) continue;
        accounts_->recordResult(players_[s].name, w == s);
    }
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
    if (frames_.size() > 1) frames_.pop_back();
    return {true, stoneName(who) + "悔棋一步，剩余悔棋次数 " + std::to_string(undoLeft_[who])};
}

Result GameSession::resign() {
    if (!game_) return needGame();
    Stone loser = game_->current();
    std::string err = game_->resign();
    if (!err.empty()) return {false, "认输失败：" + err};
    frames_.push_back(game_->makeMemento());
    recordStats();
    return {true, stoneName(loser) + "投子认负，" + stoneName(opponentOf(loser)) + "获胜"};
}

Recording GameSession::makeRecording() const {
    Recording r;
    r.frames = frames_;
    if (r.frames.empty() && game_) r.frames.push_back(game_->makeMemento());
    r.blackName = players_[BLACK].label();
    r.whiteName = players_[WHITE].label();
    return r;
}

Result GameSession::save(const std::string& file) const {
    if (!game_) return needGame();
    std::ofstream out(file);
    if (!out) return {false, "保存失败：无法写入文件 " + file};
    if (!makeRecording().writeTo(out)) return {false, "保存失败：写入 " + file + " 时出错"};
    if (!out) return {false, "保存失败：写入 " + file + " 时出错"};
    return {true, "局面与 " + std::to_string(frames_.size()) + " 帧录像已保存到 " + file};
}

Result GameSession::load(const std::string& file) {
    std::ifstream in(file);
    if (!in) return {false, "读取失败：无法打开文件 " + file};
    Recording rec;
    if (!rec.readFrom(in)) return {false, "读取失败：" + file + " 不是合法的存档"};
    const GameMemento& m = rec.frames.back();
    if (!GameFactory::hasType(m.gameType)) return {false, "读取失败：不支持的棋类 " + m.gameType};
    prepare(m.gameType, m.boardSize);
    std::string err = game_->restore(m);
    if (!err.empty()) return {false, "读取失败：" + err};
    frames_ = rec.frames;
    // 存档里记着双方显示名，读档后继续沿用
    if (players_[BLACK].name.empty() && players_[BLACK].kind != PlayerKind::AI) players_[BLACK].name = rec.blackName;
    if (players_[WHITE].name.empty() && players_[WHITE].kind != PlayerKind::AI) players_[WHITE].name = rec.whiteName;
    std::string n = std::to_string(m.boardSize);
    return {true, "已读取存档 " + file + "：" + game_->displayName() + " " + n + "×" + n + "，轮到" +
                      stoneName(game_->current()) + "（共 " + std::to_string(rec.frameCount()) + " 帧可回放）"};
}
