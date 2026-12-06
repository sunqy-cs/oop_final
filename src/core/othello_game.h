#pragma once
#include "game.h"

// 黑白棋（翻转棋）：落子必须夹住对方棋子并翻转，八个方向同时判定。
// 一方没有合法落点时被迫弃权；棋盘下满或双方都无合法落点时按棋子数判胜负。
class OthelloGame : public Game {
public:
    explicit OthelloGame(int size) : Game(size) { resetExtra(); }

    std::string type() const override { return "othello"; }
    std::string displayName() const override { return "黑白棋"; }
    bool allowsPass() const override { return true; }
    std::string scoreLabel() const override { return "棋子数"; }
    bool decidedByScore() const override { return true; }

    std::string place(int r, int c) override;
    std::string pass() override;
    std::pair<double, double> score() const override;
    std::string suggestMove() const override;
    std::vector<std::pair<int, int>> legalMoves() const override;
    std::unique_ptr<Game> clone() const override { return std::make_unique<OthelloGame>(*this); }
    std::string takeNotice() override;

    bool hasMoveFor(Stone s) const { return hasMove(s); }

protected:
    void resetExtra() override;

private:
    std::string notice_;
    // (r,c) 放 color 能翻转的棋子；不能翻转时返回 false
    static bool flips(const Board& b, int r, int c, Stone color, std::vector<std::pair<int, int>>& out);
    bool hasMove(Stone s) const;
    bool applyMove(int r, int c);  // 落子+翻转，不处理回合，调用方保证合法
    void finishByScore();
};
