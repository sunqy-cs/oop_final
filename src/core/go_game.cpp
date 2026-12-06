#include "go_game.h"
#include <queue>

namespace {
const int DR[4] = {-1, 1, 0, 0};
const int DC[4] = {0, 0, -1, 1};

// 以 (r,c) 为起点的连通棋块，以及这块棋的气数
int collectGroup(const Board& b, int r, int c, std::vector<std::pair<int, int>>& stones) {
    Stone color = b.get(r, c);
    int n = b.size();
    std::vector<char> seen(n * n, 0);
    std::queue<std::pair<int, int>> q;
    q.push({r, c});
    seen[r * n + c] = 1;
    int liberties = 0;
    while (!q.empty()) {
        auto [cr, cc] = q.front();
        q.pop();
        stones.push_back({cr, cc});
        for (int d = 0; d < 4; d++) {
            int nr = cr + DR[d], nc = cc + DC[d];
            if (!b.inBounds(nr, nc) || seen[nr * n + nc]) continue;
            Stone s = b.get(nr, nc);
            if (s == EMPTY) {
                seen[nr * n + nc] = 1;
                liberties++;
            } else if (s == color) {
                seen[nr * n + nc] = 1;
                q.push({nr, nc});
            }
        }
    }
    return liberties;
}
}  // namespace

std::string GoGame::tryMove(Stone color, int r, int c, Board& out, int& captured) const {
    if (!board_.inBounds(r, c)) return "坐标超出棋盘范围";
    if (board_.get(r, c) != EMPTY) return "该位置已有棋子";
    out = board_;
    out.set(r, c, color);
    captured = 0;
    for (int d = 0; d < 4; d++) {
        int nr = r + DR[d], nc = c + DC[d];
        if (!out.inBounds(nr, nc) || out.get(nr, nc) != opponentOf(color)) continue;
        std::vector<std::pair<int, int>> group;
        if (collectGroup(out, nr, nc, group) == 0) {
            for (auto [gr, gc] : group) out.set(gr, gc, EMPTY);
            captured += static_cast<int>(group.size());
        }
    }
    std::vector<std::pair<int, int>> mine;
    if (collectGroup(out, r, c, mine) == 0) return "该位置无气（禁止自杀）";
    if (out == prev_) return "劫争：不能立即提回";
    return "";
}

bool GoGame::hasLegalMove(Stone color) const {
    Board tmp;
    int cap;
    for (int r = 0; r < size(); r++)
        for (int c = 0; c < size(); c++)
            if (board_.get(r, c) == EMPTY && tryMove(color, r, c, tmp, cap).empty()) return true;
    return false;
}

std::vector<std::pair<int, int>> GoGame::legalMoves() const {
    std::vector<std::pair<int, int>> moves;
    if (over_) return moves;
    Board tmp;
    int cap;
    for (int r = 0; r < size(); r++)
        for (int c = 0; c < size(); c++)
            if (board_.get(r, c) == EMPTY && tryMove(cur_, r, c, tmp, cap).empty()) moves.push_back({r, c});
    return moves;
}

std::string GoGame::place(int r, int c) {
    if (over_) return "游戏已结束";
    Board next;
    int captured;
    std::string err = tryMove(cur_, r, c, next, captured);
    if (!err.empty()) return err;
    saveHistory();
    prev_ = board_;
    board_ = next;
    (cur_ == BLACK ? blackCap_ : whiteCap_) += captured;
    lastPassed_ = false;
    advanceTurn(r, c);
    if (!hasLegalMove(BLACK) && !hasLegalMove(WHITE)) finishByScore();
    return "";
}

std::string GoGame::pass() {
    if (over_) return "游戏已结束";
    saveHistory();
    bool second = lastPassed_;
    lastPassed_ = true;
    prev_ = board_;
    advanceTurn(-1, -1);
    if (second) finishByScore();
    return "";
}

std::pair<double, double> GoGame::score() const {
    int n = size();
    double black = board_.count(BLACK), white = board_.count(WHITE) + kKomi;
    std::vector<char> seen(n * n, 0);
    for (int r = 0; r < n; r++) {
        for (int c = 0; c < n; c++) {
            if (board_.get(r, c) != EMPTY || seen[r * n + c]) continue;
            // 一片空地只与一种颜色相邻时归该色所有
            int area = 0;
            bool touchB = false, touchW = false;
            std::queue<std::pair<int, int>> q;
            q.push({r, c});
            seen[r * n + c] = 1;
            while (!q.empty()) {
                auto [cr, cc] = q.front();
                q.pop();
                area++;
                for (int d = 0; d < 4; d++) {
                    int nr = cr + DR[d], nc = cc + DC[d];
                    if (!board_.inBounds(nr, nc)) continue;
                    Stone s = board_.get(nr, nc);
                    if (s == BLACK) touchB = true;
                    else if (s == WHITE) touchW = true;
                    else if (!seen[nr * n + nc]) {
                        seen[nr * n + nc] = 1;
                        q.push({nr, nc});
                    }
                }
            }
            if (touchB && !touchW) black += area;
            if (touchW && !touchB) white += area;
        }
    }
    return {black, white};
}

void GoGame::finishByScore() {
    auto [b, w] = score();
    finish(b > w ? BLACK : WHITE);
}

std::string GoGame::suggestMove() const {
    // 优先能提子的位置，否则靠近棋盘中心的第一个合法点
    Board tmp;
    int cap, bestCap = -1, bestR = -1, bestC = -1, bestDist = 1 << 30;
    int mid = size() / 2;
    for (int r = 0; r < size(); r++) {
        for (int c = 0; c < size(); c++) {
            if (board_.get(r, c) != EMPTY || !tryMove(cur_, r, c, tmp, cap).empty()) continue;
            int dist = (r - mid) * (r - mid) + (c - mid) * (c - mid);
            if (cap > bestCap || (cap == bestCap && dist < bestDist)) {
                bestCap = cap;
                bestDist = dist;
                bestR = r;
                bestC = c;
            }
        }
    }
    if (bestR < 0) return "无处可下，建议虚着（pass）";
    std::string pos = "(" + std::to_string(bestR + 1) + ", " + std::to_string(bestC + 1) + ")";
    return bestCap > 0 ? "可以在 " + pos + " 提掉 " + std::to_string(bestCap) + " 子" : "可以考虑 " + pos;
}

void GoGame::saveExtra(GameMemento& m) const {
    m.prevGrid = prev_.toVec();
    m.lastPassed = lastPassed_;
    m.blackCaptures = blackCap_;
    m.whiteCaptures = whiteCap_;
}

void GoGame::loadExtra(const GameMemento& m) {
    prev_.fromVec(m.prevGrid);
    lastPassed_ = m.lastPassed;
    blackCap_ = m.blackCaptures;
    whiteCap_ = m.whiteCaptures;
}

void GoGame::resetExtra() {
    prev_.clear();
    lastPassed_ = false;
    blackCap_ = whiteCap_ = 0;
}
