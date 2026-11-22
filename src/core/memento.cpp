#include "memento.h"
#include <istream>
#include <ostream>

void GameMemento::writeTo(std::ostream& out) const {
    out << "type " << gameType << "\n"
        << "size " << boardSize << "\n"
        << "current " << currentPlayer << "\n"
        << "lastPassed " << lastPassed << "\n"
        << "gameOver " << gameOver << "\n"
        << "resigned " << resigned << "\n"
        << "winner " << winner << "\n"
        << "captures " << blackCaptures << " " << whiteCaptures << "\n"
        << "moveCount " << moveCount << "\n"
        << "lastMove " << lastRow << " " << lastCol << "\n"
        << "grid";
    for (int v : grid) out << " " << v;
    out << "\nprevGrid";
    for (int v : prevGrid) out << " " << v;
    out << "\n";
}

static bool readCells(std::istream& in, const char* key, int total, std::vector<int>& dst) {
    std::string k;
    if (!(in >> k) || k != key) return false;
    dst.assign(total, 0);
    for (int& v : dst)
        if (!(in >> v) || v < 0 || v > 2) return false;
    return true;
}

bool GameMemento::readFrom(std::istream& in) {
    std::string k;
    int lp = 0, go = 0, rs = 0;
    if (!(in >> k >> gameType) || k != "type") return false;
    if (!(in >> k >> boardSize) || k != "size" || boardSize < 8 || boardSize > 19) return false;
    if (!(in >> k >> currentPlayer) || k != "current" || (currentPlayer != 1 && currentPlayer != 2)) return false;
    if (!(in >> k >> lp) || k != "lastPassed") return false;
    if (!(in >> k >> go) || k != "gameOver") return false;
    if (!(in >> k >> rs) || k != "resigned") return false;
    if (!(in >> k >> winner) || k != "winner" || winner < 0 || winner > 2) return false;
    if (!(in >> k >> blackCaptures >> whiteCaptures) || k != "captures" || blackCaptures < 0 || whiteCaptures < 0)
        return false;
    if (!(in >> k >> moveCount) || k != "moveCount" || moveCount < 0) return false;
    if (!(in >> k >> lastRow >> lastCol) || k != "lastMove" || lastRow < -1 || lastRow >= boardSize ||
        lastCol < -1 || lastCol >= boardSize)
        return false;
    lastPassed = lp != 0;
    gameOver = go != 0;
    resigned = rs != 0;
    int total = boardSize * boardSize;
    return readCells(in, "grid", total, grid) && readCells(in, "prevGrid", total, prevGrid);
}
