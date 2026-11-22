#pragma once
#include <iosfwd>
#include <string>
#include <vector>

// 备忘录模式：游戏状态快照，只存数据，由具体游戏负责生成和恢复
struct GameMemento {
    std::string gameType;
    int boardSize = 0;
    std::vector<int> grid;
    std::vector<int> prevGrid;  // 围棋劫争检测用
    int currentPlayer = 1;
    bool lastPassed = false;
    bool gameOver = false;
    bool resigned = false;  // 是否因认输结束
    int winner = 0;
    int blackCaptures = 0;
    int whiteCaptures = 0;
    int moveCount = 0;
    int lastRow = -1, lastCol = -1;  // 最近一手位置，-1 表示虚着或无

    void writeTo(std::ostream& out) const;
    bool readFrom(std::istream& in);  // 格式或数值不合法时返回 false
};
