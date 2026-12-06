#include "ai_strategy.h"
#include <algorithm>

std::pair<int, int> RandomAI::chooseMove(const Game& g) const {
    auto moves = g.legalMoves();
    if (moves.empty()) return {-1, -1};
    std::uniform_int_distribution<size_t> pick(0, moves.size() - 1);
    return moves[pick(rng_)];
}

double HeuristicAI::positionWeight(const std::string& type, int n, int r, int c) {
    if (type != "othello") return 1.0;  // 其他棋类只按子数评分
    int wr = std::min(r, n - 1 - r), wc = std::min(c, n - 1 - c);
    if (wr == 0 && wc == 0) return 100;  // 角：永远稳定
    if (wr == 1 && wc == 1) return -25;  // 次角：把角送给对方
    if (wr + wc == 1) return 8;          // 边
    if (wr == 0 || wc == 0) return 4;
    return 1;
}

double HeuristicAI::staticEval(const Game& g) const {
    Stone me = g.current();
    if (g.isOver()) return g.winner() == me ? 1e5 : (g.winner() == EMPTY ? 0 : -1e5);
    auto [b, w] = g.score();
    double material = (me == BLACK ? b - w : w - b);
    double pos = 0;
    if (g.type() == "othello") {
        Stone opp = opponentOf(me);
        for (int r = 0; r < g.size(); r++)
            for (int c = 0; c < g.size(); c++) {
                Stone s = g.board().get(r, c);
                if (s == me) pos += positionWeight(g.type(), g.size(), r, c);
                else if (s == opp) pos -= positionWeight(g.type(), g.size(), r, c);
            }
    }
    // 行动力：自己的可选着法多、对方少，局面对自己更有利
    double mobility = static_cast<double>(g.legalMoves().size());
    return material + 0.5 * pos + mobility;
}

double HeuristicAI::search(const Game& g, int depth) const {
    if (depth == 0 || g.isOver()) return staticEval(g);
    auto moves = g.legalMoves();
    if (moves.empty()) {
        auto sim = g.clone();
        if (!sim->pass().empty()) return staticEval(g);
        // 被迫弃权时行棋方不变，视角不翻转
        return search(*sim, depth - 1);
    }
    double best = -1e18;
    for (auto [r, c] : moves) {
        auto sim = g.clone();
        if (!sim->place(r, c).empty()) continue;
        double v = (sim->current() == g.current()) ? search(*sim, depth - 1) : -search(*sim, depth - 1);
        best = std::max(best, v);
    }
    return best;
}

std::pair<int, int> HeuristicAI::chooseMove(const Game& g) const {
    auto moves = g.legalMoves();
    if (moves.empty()) return {-1, -1};
    std::pair<int, int> best = moves.front();
    double bestScore = -1e18;
    for (auto [r, c] : moves) {
        auto sim = g.clone();
        if (!sim->place(r, c).empty()) continue;
        double v = (sim->current() == g.current()) ? search(*sim, 1) : -search(*sim, 1);
        if (v > bestScore) {
            bestScore = v;
            best = {r, c};
        }
    }
    return best;
}

std::shared_ptr<AIStrategy> makeAI(int level) {
    if (level == 1) return std::make_shared<RandomAI>();
    if (level == 2) return std::make_shared<HeuristicAI>();
    return nullptr;
}
