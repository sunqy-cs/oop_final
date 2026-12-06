#include "othello_game.h"
#include <algorithm>

namespace {
const int DR[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
const int DC[8] = {-1, 0, 1, -1, 1, -1, 0, 1};
}  // namespace

bool OthelloGame::flips(const Board& b, int r, int c, Stone color,
                        std::vector<std::pair<int, int>>& out) {
    out.clear();
    if (!b.inBounds(r, c) || b.get(r, c) != EMPTY) return false;
    Stone opp = opponentOf(color);
    for (int d = 0; d < 8; d++) {
        // 先沿方向收集连续的对方棋子，直到遇到自己的棋子才能翻转
        std::vector<std::pair<int, int>> line;
        int nr = r + DR[d], nc = c + DC[d];
        while (b.inBounds(nr, nc) && b.get(nr, nc) == opp) {
            line.push_back({nr, nc});
            nr += DR[d];
            nc += DC[d];
        }
        if (!line.empty() && b.inBounds(nr, nc) && b.get(nr, nc) == color) out.insert(out.end(), line.begin(), line.end());
    }
    return !out.empty();
}

bool OthelloGame::hasMove(Stone s) const {
    std::vector<std::pair<int, int>> tmp;
    for (int r = 0; r < size(); r++)
        for (int c = 0; c < size(); c++)
            if (flips(board_, r, c, s, tmp)) return true;
    return false;
}

std::vector<std::pair<int, int>> OthelloGame::legalMoves() const {
    std::vector<std::pair<int, int>> moves;
    if (over_) return moves;
    std::vector<std::pair<int, int>> tmp;
    for (int r = 0; r < size(); r++)
        for (int c = 0; c < size(); c++)
            if (flips(board_, r, c, cur_, tmp)) moves.push_back({r, c});
    return moves;
}

bool OthelloGame::applyMove(int r, int c) {
    std::vector<std::pair<int, int>> flipped;
    if (!flips(board_, r, c, cur_, flipped)) return false;
    board_.set(r, c, cur_);
    for (auto [fr, fc] : flipped) board_.set(fr, fc, cur_);
    return true;
}

std::string OthelloGame::place(int r, int c) {
    if (over_) return "游戏已结束";
    if (!board_.inBounds(r, c)) return "坐标超出棋盘范围";
    if (board_.get(r, c) != EMPTY) return "该位置已有棋子";
    std::vector<std::pair<int, int>> flipped;
    if (!flips(board_, r, c, cur_, flipped)) return "该位置不合法：必须夹住至少一枚对方棋子";

    saveHistory();
    notice_.clear();
    Stone mover = cur_;
    applyMove(r, c);
    advanceTurn(r, c);

    if (!hasMove(cur_)) {
        if (!hasMove(mover)) {
            finishByScore();
        } else {
            // 对方被迫弃权，这手仍归刚下棋的一方
            notice_ = stoneName(cur_) + "无合法落点，被迫弃权";
            cur_ = mover;
        }
    }
    return "";
}

std::string OthelloGame::pass() {
    if (over_) return "游戏已结束";
    if (hasMove(cur_)) return "本回合还有合法落点，不能主动弃权";
    saveHistory();
    notice_.clear();
    Stone passer = cur_;
    advanceTurn(-1, -1);
    if (!hasMove(cur_)) finishByScore();
    else notice_ = stoneName(passer) + "无合法落点，被迫弃权";
    return "";
}

std::pair<double, double> OthelloGame::score() const {
    return {static_cast<double>(board_.count(BLACK)), static_cast<double>(board_.count(WHITE))};
}

void OthelloGame::finishByScore() {
    auto [b, w] = score();
    finish(b > w ? BLACK : (w > b ? WHITE : EMPTY));
}

std::string OthelloGame::suggestMove() const {
    auto moves = legalMoves();
    if (moves.empty()) return "无处可下，建议虚着（pass）";
    // 角位最稳、角旁最危险，其余位置按与角的关系粗略排序
    int n = size();
    auto weight = [n](int r, int c) {
        int wr = std::min(r, n - 1 - r), wc = std::min(c, n - 1 - c);
        if (wr == 0 && wc == 0) return 100;   // 角
        if (wr + wc <= 1) return 10;          // 边
        if (wr == 1 && wc == 1) return -20;   // 次角
        return 1;
    };
    auto best = *std::max_element(moves.begin(), moves.end(),
                                  [&](auto a, auto b) { return weight(a.first, a.second) < weight(b.first, b.second); });
    std::string pos = "(" + std::to_string(best.first + 1) + ", " + std::to_string(best.second + 1) + ")";
    return "可以考虑 " + pos;
}

std::string OthelloGame::takeNotice() {
    std::string s = notice_;
    notice_.clear();
    return s;
}

void OthelloGame::resetExtra() {
    notice_.clear();
    int a = size() / 2 - 1, b = a + 1;
    board_.set(a, a, WHITE);
    board_.set(a, b, BLACK);
    board_.set(b, a, BLACK);
    board_.set(b, b, WHITE);
}
