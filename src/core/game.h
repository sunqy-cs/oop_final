#pragma once
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "board.h"
#include "memento.h"

// 平台后端的棋类抽象。公共流程（悔棋、认输、快照、重开）在基类实现，
// 具体规则（落子、虚着、计分、提示）由子类重写——模板方法。
// 所有修改操作返回空串表示成功，否则返回错误原因。
class Game {
public:
    explicit Game(int size) : board_(size) {}
    virtual ~Game() = default;

    virtual std::string type() const = 0;         // "go" / "gomoku"，存档用
    virtual std::string displayName() const = 0;  // "围棋" / "五子棋"
    virtual bool allowsPass() const { return false; }
    virtual std::string scoreLabel() const = 0;   // 结束时得分的含义
    virtual bool decidedByScore() const { return false; }  // 终局胜负是否由计分决定

    virtual std::string place(int r, int c) = 0;
    virtual std::string pass() { return displayName() + "不允许虚着"; }
    virtual std::pair<double, double> score() const = 0;  // 黑、白
    virtual std::string suggestMove() const = 0;

    // 当前行棋方的全部合法落点。AI、网络同步都只依赖这个公共接口，
    // 不需要知道具体棋类的规则。
    virtual std::vector<std::pair<int, int>> legalMoves() const = 0;
    // 深拷贝，供 AI 试探性落子；子类一行实现即可（成员都是值类型）
    virtual std::unique_ptr<Game> clone() const = 0;

    // 规则导致的被动事件（如黑白棋对手被迫弃权），读取后清空
    virtual std::string takeNotice() { return ""; }

    std::string undo();
    std::string resign();
    void reset();

    GameMemento makeMemento() const;
    std::string restore(const GameMemento& m);  // 读档：清空悔棋历史

    int size() const { return board_.size(); }
    const Board& board() const { return board_; }
    Stone current() const { return cur_; }
    bool isOver() const { return over_; }
    Stone winner() const { return winner_; }  // 结束且为 EMPTY 表示平局
    bool resigned() const { return resigned_; }
    int moveCount() const { return moves_; }
    int lastRow() const { return lastR_; }
    int lastCol() const { return lastC_; }
    bool canUndo() const { return !history_.empty(); }
    Stone lastActor() const;  // 下一次悔棋会撤销谁的操作

protected:
    Board board_;
    Stone cur_ = BLACK;
    bool over_ = false;
    bool resigned_ = false;
    Stone winner_ = EMPTY;
    int moves_ = 0;
    int lastR_ = -1, lastC_ = -1;

    void saveHistory() { history_.push_back(makeMemento()); }
    void finish(Stone w) { over_ = true; winner_ = w; }
    void advanceTurn(int r, int c) {
        moves_++;
        lastR_ = r;
        lastC_ = c;
        cur_ = opponentOf(cur_);
    }

    // 子类各自的附加状态
    virtual void saveExtra(GameMemento&) const {}
    virtual void loadExtra(const GameMemento&) {}
    virtual void resetExtra() {}

private:
    std::vector<GameMemento> history_;
    void apply(const GameMemento& m);
};
