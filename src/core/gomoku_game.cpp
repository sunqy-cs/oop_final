#include "gomoku_game.h"

int GomokuGame::lineLength(const Board& b, int r, int c, Stone s) const {
    static const int dR[4] = {0, 1, 1, 1};
    static const int dC[4] = {1, 0, 1, -1};
    int best = 0;
    for (int d = 0; d < 4; d++) {
        int len = 1;
        for (int sign = -1; sign <= 1; sign += 2)
            for (int k = 1; k < 5; k++) {
                int nr = r + sign * k * dR[d], nc = c + sign * k * dC[d];
                if (!b.inBounds(nr, nc) || b.get(nr, nc) != s) break;
                len++;
            }
        best = std::max(best, len);
    }
    return best;
}

std::string GomokuGame::place(int r, int c) {
    if (over_) return "游戏已结束";
    if (!board_.inBounds(r, c)) return "坐标超出棋盘范围";
    if (board_.get(r, c) != EMPTY) return "该位置已有棋子";
    saveHistory();
    board_.set(r, c, cur_);
    Stone mover = cur_;
    advanceTurn(r, c);
    if (lineLength(board_, r, c, mover) >= 5) finish(mover);
    else if (board_.isFull()) finish(EMPTY);
    return "";
}

std::pair<double, double> GomokuGame::score() const {
    return {static_cast<double>(board_.count(BLACK)), static_cast<double>(board_.count(WHITE))};
}

std::vector<std::pair<int, int>> GomokuGame::legalMoves() const {
    std::vector<std::pair<int, int>> moves;
    if (over_) return moves;
    for (int r = 0; r < size(); r++)
        for (int c = 0; c < size(); c++)
            if (board_.get(r, c) == EMPTY) moves.push_back({r, c});
    return moves;
}

std::string GomokuGame::suggestMove() const {
    // 评分：自己能连成的长度优先，其次能挡住对方的长度
    int bestR = -1, bestC = -1, bestScore = -1;
    Stone opp = opponentOf(cur_);
    for (int r = 0; r < size(); r++) {
        for (int c = 0; c < size(); c++) {
            if (board_.get(r, c) != EMPTY) continue;
            Board tmp = board_;
            tmp.set(r, c, cur_);
            int mine = lineLength(tmp, r, c, cur_);
            tmp.set(r, c, opp);
            int theirs = lineLength(tmp, r, c, opp);
            int s = (mine >= 5 ? 1000 : 0) + (theirs >= 5 ? 500 : 0) + mine * 10 + theirs * 9;
            if (s > bestScore) {
                bestScore = s;
                bestR = r;
                bestC = c;
            }
        }
    }
    if (bestR < 0) return "棋盘已满";
    std::string pos = "(" + std::to_string(bestR + 1) + ", " + std::to_string(bestC + 1) + ")";
    if (bestScore >= 1000) return "在 " + pos + " 落子即可获胜";
    if (bestScore >= 500) return "对方即将连五，请在 " + pos + " 防守";
    return "可以考虑 " + pos;
}
