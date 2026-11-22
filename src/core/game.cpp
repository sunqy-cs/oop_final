#include "game.h"

std::string Game::undo() {
    if (history_.empty()) return "没有可以悔的棋";
    GameMemento m = history_.back();
    history_.pop_back();
    apply(m);
    return "";
}

std::string Game::resign() {
    if (over_) return "游戏已结束";
    saveHistory();
    resigned_ = true;
    finish(opponentOf(cur_));
    return "";
}

void Game::reset() {
    board_.clear();
    cur_ = BLACK;
    over_ = false;
    resigned_ = false;
    winner_ = EMPTY;
    moves_ = 0;
    lastR_ = lastC_ = -1;
    history_.clear();
    resetExtra();
}

Stone Game::lastActor() const {
    return history_.empty() ? EMPTY : static_cast<Stone>(history_.back().currentPlayer);
}

GameMemento Game::makeMemento() const {
    GameMemento m;
    m.gameType = type();
    m.boardSize = size();
    m.grid = board_.toVec();
    m.prevGrid = m.grid;
    m.currentPlayer = cur_;
    m.gameOver = over_;
    m.resigned = resigned_;
    m.winner = winner_;
    m.moveCount = moves_;
    m.lastRow = lastR_;
    m.lastCol = lastC_;
    saveExtra(m);
    return m;
}

std::string Game::restore(const GameMemento& m) {
    if (m.gameType != type()) return "存档类型与当前棋类不一致";
    if (m.boardSize != size()) return "存档棋盘大小与当前棋盘不一致";
    apply(m);
    history_.clear();
    return "";
}

void Game::apply(const GameMemento& m) {
    board_.fromVec(m.grid);
    cur_ = static_cast<Stone>(m.currentPlayer);
    over_ = m.gameOver;
    resigned_ = m.resigned;
    winner_ = static_cast<Stone>(m.winner);
    moves_ = m.moveCount;
    lastR_ = m.lastRow;
    lastC_ = m.lastCol;
    loadExtra(m);
}
