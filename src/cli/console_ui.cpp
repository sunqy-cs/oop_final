#include "console_ui.h"
#include <iomanip>
#include "../core/go_game.h"

void HeaderComponent::render(std::ostream& out, const ViewState& v) const {
    const Game* g = v.game();
    out << "========== 棋类对战平台";
    if (g) out << " · " << g->displayName() << " " << g->size() << "×" << g->size();
    out << " ==========\n";
}

void BoardComponent::render(std::ostream& out, const ViewState& v) const {
    const Game* g = v.game();
    if (!g) return;
    const Board& b = g->board();
    out << "    ";
    for (int c = 0; c < b.size(); c++) out << std::setw(2) << c + 1 << " ";
    out << "\n";
    for (int r = 0; r < b.size(); r++) {
        out << std::setw(3) << r + 1 << " ";
        for (int c = 0; c < b.size(); c++) {
            bool last = (r == g->lastRow() && c == g->lastCol());
            out << (last ? "[" : " ") << StoneFactory::symbol(b.get(r, c)) << (last ? "]" : " ");
        }
        out << "\n";
    }
}

void StatusComponent::render(std::ostream& out, const ViewState& v) const {
    const Game* g = v.game();
    if (v.gameOverride) {
        out << v.statusText << "\n";
        if (g->isOver())
            out << ">> 本局已结束："
                << (g->winner() == EMPTY ? "平局" : stoneName(g->winner()) + "获胜") << "\n";
        return;
    }
    if (!g) {
        out << "当前没有对局\n";
        return;
    }
    out << "黑方：" << v.session.playerLabel(BLACK) << "  白方：" << v.session.playerLabel(WHITE) << "\n";
    out << "黑棋 " << StoneFactory::symbol(BLACK) << "  白棋 " << StoneFactory::symbol(WHITE)
        << "   已下 " << g->moveCount() << " 手";
    if (auto go = dynamic_cast<const GoGame*>(g))
        out << "   提子 黑" << go->captures(BLACK) << " 白" << go->captures(WHITE);
    out << "   剩余悔棋 黑" << v.session.undoLeft(BLACK) << " 白" << v.session.undoLeft(WHITE) << "\n";
    if (g->isOver()) out << ">> " << v.session.outcome() << "\n";
    else out << ">> 轮到 " << stoneName(g->current()) << " " << StoneFactory::symbol(g->current()) << " 行棋\n";
}

void MessageComponent::render(std::ostream& out, const ViewState& v) const {
    if (!v.message.empty()) out << "[反馈] " << v.message << "\n";
}

std::vector<std::string> HintComponent::operations(const GameSession& s) {
    const Game* g = s.game();
    std::vector<std::string> ops;
    if (s.inProgress()) {
        ops.push_back("place <行> <列>   在指定位置落子");
        if (g->allowsPass()) ops.push_back("pass              虚着（不落子）");
        ops.push_back("undo              悔棋一步");
        ops.push_back("resign            投子认负");
        ops.push_back("restart           重新开始本局");
    } else {
        ops.push_back("start <go|gomoku|othello> <8-19> [黑方] [白方]   开始新游戏");
        if (g) ops.push_back("restart / undo    重开本局 / 撤销最后一步");
    }
    if (g) ops.push_back("save <文件>       保存当前局面");
    ops.push_back("load <文件>       读取存档覆盖当前局面");
    ops.push_back("hint              隐藏/显示本提示    help 全部指令    exit 退出");
    return ops;
}

void HintComponent::render(std::ostream& out, const ViewState& v) const {
    if (!v.showHint) {
        out << "（操作提示已隐藏，输入 hint 重新显示）\n";
        return;
    }
    out << "操作提示：\n";
    for (auto& op : operations(v.session)) out << "  " << op << "\n";
    if (v.session.inProgress()) out << "  落子建议：" << v.session.game()->suggestMove() << "\n";
}

void SeparatorComponent::render(std::ostream& out, const ViewState&) const {
    out << std::string(48, '-') << "\n";
}
