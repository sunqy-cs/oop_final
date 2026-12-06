#pragma once
#include "game.h"

// 围棋：提子、禁自杀、劫争；双方连续虚着或双方都无处可下时按数子法（贴 7.5 子）判胜负
class GoGame : public Game {
public:
    static constexpr double kKomi = 7.5;

    explicit GoGame(int size) : Game(size), prev_(size) {}

    std::string type() const override { return "go"; }
    std::string displayName() const override { return "围棋"; }
    bool allowsPass() const override { return true; }
    std::string scoreLabel() const override { return "数子法（白贴 7.5 子）"; }
    bool decidedByScore() const override { return true; }

    std::string place(int r, int c) override;
    std::string pass() override;
    std::pair<double, double> score() const override;
    std::string suggestMove() const override;
    std::vector<std::pair<int, int>> legalMoves() const override;
    std::unique_ptr<Game> clone() const override { return std::make_unique<GoGame>(*this); }

    int captures(Stone s) const { return s == BLACK ? blackCap_ : whiteCap_; }
    bool lastWasPass() const { return lastPassed_; }

protected:
    void saveExtra(GameMemento& m) const override;
    void loadExtra(const GameMemento& m) override;
    void resetExtra() override;

private:
    Board prev_;  // 上一手之前的局面，用于判断劫争
    bool lastPassed_ = false;
    int blackCap_ = 0, whiteCap_ = 0;  // 各方累计提子数

    // 在当前局面上试下一手；合法时把结果写进 out 并返回空串
    std::string tryMove(Stone color, int r, int c, Board& out, int& captured) const;
    bool hasLegalMove(Stone color) const;
    void finishByScore();
};
