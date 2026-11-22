#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include "../src/cli/console_client.h"
#include "../src/core/command.h"
#include "../src/core/game_factory.h"
#include "../src/core/go_game.h"
#include "../src/core/gomoku_game.h"

static int failed = 0, passed = 0;
#define CHECK(cond)                                                       \
    do {                                                                  \
        if (cond) passed++;                                               \
        else {                                                            \
            failed++;                                                     \
            std::printf("  失败 %s:%d  %s\n", __FILE__, __LINE__, #cond); \
        }                                                                 \
    } while (0)

static void testGoCaptureAndRules() {
    GoGame g(9);
    // 黑围住白 (1,1)
    CHECK(g.place(0, 1).empty());  // 黑
    CHECK(g.place(1, 1).empty());  // 白
    CHECK(g.place(1, 0).empty());  // 黑
    CHECK(g.place(5, 5).empty());  // 白
    CHECK(g.place(1, 2).empty());  // 黑
    CHECK(g.place(5, 6).empty());  // 白
    CHECK(g.place(2, 1).empty());  // 黑提白
    CHECK(g.board().get(1, 1) == EMPTY);
    CHECK(g.captures(BLACK) == 1);
    CHECK(g.place(1, 1) == "该位置无气（禁止自杀）");  // 白自杀
    CHECK(g.place(0, 1) == "该位置已有棋子");
    CHECK(g.place(-1, 3) == "坐标超出棋盘范围");
}

static void testGoKo() {
    GoGame g(9);
    // 经典劫形：黑 (0,1)(1,0)(2,1)，白 (0,2)(1,3)(2,2)(1,1)，黑提 (1,1) 后白不能立刻提回
    int seq[][2] = {{0, 1}, {0, 2}, {1, 0}, {1, 3}, {2, 1}, {2, 2}, {8, 8}, {1, 1}};
    for (auto& m : seq) CHECK(g.place(m[0], m[1]).empty());
    CHECK(g.place(1, 2).empty());  // 黑提白 (1,1)
    CHECK(g.board().get(1, 1) == EMPTY);
    CHECK(g.place(1, 1) == "劫争：不能立即提回");
    CHECK(g.place(7, 7).empty());  // 白找劫材
}

static void testGoPassEnds() {
    GoGame g(9);
    CHECK(g.place(4, 4).empty());
    CHECK(g.pass().empty());
    CHECK(!g.isOver());
    CHECK(g.pass().empty());
    CHECK(g.isOver());
    auto [b, w] = g.score();
    CHECK(b == 81 && w == GoGame::kKomi);  // 黑一子独占全盘
    CHECK(g.winner() == BLACK);
}

static void testGomokuWinAndDraw() {
    GomokuGame g(15);
    for (int i = 0; i < 4; i++) {
        CHECK(g.place(7, i).empty());
        CHECK(g.place(8, i).empty());
    }
    CHECK(g.place(7, 4).empty());
    CHECK(g.isOver() && g.winner() == BLACK);
    CHECK(g.place(0, 0) == "游戏已结束");
    CHECK(!g.pass().empty());

    // 8×8 下满且无五连 → 平局
    GomokuGame d(8);
    GameMemento m = d.makeMemento();
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++) m.grid[r * 8 + c] = ((c + (r % 4 == 3 ? 2 : 0)) / 2) % 2 == 0 ? BLACK : WHITE;
    m.grid[63] = EMPTY;
    CHECK(d.restore(m).empty());
    CHECK(d.place(7, 7).empty());
    CHECK(d.isOver() && d.winner() == EMPTY);
}

static void testSession() {
    GameSession s;
    CHECK(!s.place(0, 0).ok);
    CHECK(!s.start("chess", 9).ok);
    CHECK(!s.start("go", 7).ok);
    CHECK(!s.start("go", 20).ok);
    CHECK(s.start("go", 9).ok);
    CHECK(!s.start("gomoku", 15).ok);  // 对局中不能 start
    CHECK(!s.undo().ok);               // 无棋可悔

    // 每方最多悔棋 3 次
    for (int i = 0; i < 4; i++) {
        CHECK(s.place(0, i).ok);
        if (i < 3) CHECK(s.undo().ok);
        else CHECK(!s.undo().ok);
    }
    CHECK(s.undoLeft(BLACK) == 0 && s.undoLeft(WHITE) == 3);

    CHECK(s.resign().ok);
    CHECK(s.game()->isOver() && s.game()->winner() == BLACK);  // 白认输
    CHECK(s.outcome() == "游戏结束：白棋认输，黑棋获胜");
    CHECK(s.start("gomoku", 15).ok);                            // 结束后可以 start
    CHECK(s.restart().ok);
    CHECK(s.undoLeft(BLACK) == 3);
}

static void testSaveLoad() {
    const char* file = "/tmp/bigwork_test.sav";
    GameSession s;
    CHECK(s.start("go", 9).ok);
    CHECK(s.place(2, 2).ok);
    CHECK(s.place(3, 3).ok);
    CHECK(s.pass().ok);
    CHECK(s.save(file).ok);

    GameSession t;
    CHECK(t.start("gomoku", 15).ok);
    CHECK(t.load(file).ok);  // 覆盖进行中的五子棋
    CHECK(t.game()->type() == "go" && t.game()->size() == 9);
    CHECK(t.game()->board().get(2, 2) == BLACK && t.game()->board().get(3, 3) == WHITE);
    CHECK(t.game()->current() == WHITE && t.game()->moveCount() == 3);
    CHECK(dynamic_cast<const GoGame*>(t.game())->lastWasPass());
    CHECK(!t.undo().ok);  // 读档后无历史

    CHECK(!t.save("/nonexistent_dir/x.sav").ok);
    CHECK(!t.load("/nonexistent_file.sav").ok);
    std::ofstream("/tmp/bigwork_bad.sav") << "type go\nsize 30\n";
    CHECK(!t.load("/tmp/bigwork_bad.sav").ok);
    CHECK(t.game()->type() == "go");  // 读取失败不破坏当前局面
}

static void testParser() {
    std::string err;
    CHECK(CommandParser::parse("place 3 4", err) != nullptr);
    CHECK(CommandParser::parse("place 3", err) == nullptr && !err.empty());
    CHECK(CommandParser::parse("place a b", err) == nullptr);
    CHECK(CommandParser::parse("start go", err) == nullptr);
    CHECK(CommandParser::parse("save", err) == nullptr);
    CHECK(CommandParser::parse("undo 2", err) == nullptr);
    CHECK(CommandParser::parse("fly", err) == nullptr);
    CHECK(CommandParser::parse("pass", err) != nullptr);
}

static void testConsoleClient() {
    std::istringstream in("start go 9\nplace 1 1\nhint\nhint\nfoo\nexit\n");
    std::ostringstream out;
    ConsoleClient c(in, out);
    c.run();
    std::string s = out.str();
    CHECK(s.find("黑棋落子 (1, 1)") != std::string::npos);
    CHECK(s.find("已隐藏操作提示") != std::string::npos);
    CHECK(s.find("已显示操作提示") != std::string::npos);
    CHECK(s.find("未知指令：foo") != std::string::npos);
    CHECK(s.find("再见") != std::string::npos);
}

int main() {
    testGoCaptureAndRules();
    testGoKo();
    testGoPassEnds();
    testGomokuWinAndDraw();
    testSession();
    testSaveLoad();
    testParser();
    testConsoleClient();
    std::printf("通过 %d 项，失败 %d 项\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
