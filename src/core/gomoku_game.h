#pragma once
#include "game.h"

// 五子棋：任一方向连成五子获胜，棋盘下满为平局，不允许虚着
class GomokuGame : public Game {
public:
    explicit GomokuGame(int size) : Game(size) {}

    std::string type() const override { return "gomoku"; }
    std::string displayName() const override { return "五子棋"; }
    std::string scoreLabel() const override { return "盘面棋子数"; }

    std::string place(int r, int c) override;
    std::pair<double, double> score() const override;
    std::string suggestMove() const override;
    std::vector<std::pair<int, int>> legalMoves() const override;
    std::unique_ptr<Game> clone() const override { return std::make_unique<GomokuGame>(*this); }

private:
    int lineLength(const Board& b, int r, int c, Stone s) const;  // 经过 (r,c) 的最长同色连线
};
