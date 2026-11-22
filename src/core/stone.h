#pragma once
#include <string>

enum Stone { EMPTY = 0, BLACK = 1, WHITE = 2 };

inline Stone opponentOf(Stone s) { return s == BLACK ? WHITE : BLACK; }

inline std::string stoneName(Stone s) {
    if (s == BLACK) return "黑棋";
    if (s == WHITE) return "白棋";
    return "无";
}

// 享元模式：三种棋子的显示符号全局只存一份，所有格子共享
class StoneFactory {
public:
    static const std::string& symbol(Stone s) {
        static const std::string sym[3] = {"·", "●", "○"};
        return sym[static_cast<int>(s)];
    }
};
