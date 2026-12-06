#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include "../src/cli/console_client.h"
#include "../src/core/command.h"
#include "../src/core/game_factory.h"
#include "../src/core/go_game.h"
#include "../src/core/gomoku_game.h"
#include "../src/core/account.h"
#include "../src/core/ai_strategy.h"
#include "../src/core/recording.h"
#include "../src/core/replay_session.h"
#include "../src/core/othello_game.h"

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

static void testOthelloInitialAndFlip() {
    OthelloGame g(8);
    CHECK(g.board().get(3, 3) == WHITE && g.board().get(3, 4) == BLACK);
    CHECK(g.board().get(4, 3) == BLACK && g.board().get(4, 4) == WHITE);
    CHECK(g.board().count(BLACK) == 2 && g.board().count(WHITE) == 2);
    CHECK(g.current() == BLACK);
    CHECK(g.legalMoves().size() == 4);
    CHECK(g.place(0, 0) == "该位置不合法：必须夹住至少一枚对方棋子");
    CHECK(g.place(-1, 0) == "坐标超出棋盘范围");
    CHECK(g.place(3, 3) == "该位置已有棋子");

    CHECK(g.place(2, 3).empty());  // 黑在 (2,3) 夹住 (3,3) 白子
    CHECK(g.board().get(3, 3) == BLACK);
    CHECK(g.board().count(BLACK) == 4 && g.board().count(WHITE) == 1);
    CHECK(g.current() == WHITE);
    CHECK(!g.legalMoves().empty());
    CHECK(!g.pass().empty());  // 有合法落点不能主动弃权
}

static void testOthelloForcedPass() {
    OthelloGame g(8);
    GameMemento m = g.makeMemento();
    m.grid.assign(64, EMPTY);
    m.grid[0 * 8 + 1] = WHITE;  // (0,1)
    m.grid[0 * 8 + 2] = BLACK;  // (0,2)
    m.grid[7 * 8 + 0] = BLACK;  // (7,0)
    m.grid[7 * 8 + 1] = WHITE;  // (7,1)
    m.currentPlayer = BLACK;
    CHECK(g.restore(m).empty());
    CHECK(g.place(0, 0).empty());  // 黑翻转 (0,1)
    CHECK(g.current() == BLACK);   // 白无子可下，被迫弃权，仍轮黑
    CHECK(g.takeNotice().find("被迫弃权") != std::string::npos);
    CHECK(g.takeNotice().empty());  // 读取一次后清空
}

static void testOthelloEndByScore() {
    OthelloGame g(8);
    GameMemento m = g.makeMemento();
    m.grid.assign(64, BLACK);
    m.grid[0] = WHITE;   // (0,0) 白
    m.grid[62] = EMPTY;  // (7,6) 空（不在 (0,0) 的斜线上）
    m.currentPlayer = WHITE;
    CHECK(g.restore(m).empty());
    CHECK(g.legalMoves().empty());
    CHECK(g.place(7, 6) == "该位置不合法：必须夹住至少一枚对方棋子");
    CHECK(g.pass().empty());
    CHECK(g.isOver());
    CHECK(g.winner() == BLACK);
}

// AI 对局：双方都由策略驱动，无合法着法时虚着，返回终局胜者
static Stone playAIGame(Game& g, const AIStrategy& black, const AIStrategy& white) {
    for (int step = 0; step < 5000 && !g.isOver(); step++) {
        const AIStrategy& ai = g.current() == BLACK ? black : white;
        auto m = ai.chooseMove(g);
        if (m.first < 0) {
            if (g.pass().empty()) continue;
            break;
        }
        if (!g.place(m.first, m.second).empty()) break;  // AI 走了非法着法
    }
    return g.isOver() ? g.winner() : EMPTY;
}

static void testAI() {
    // 一级 AI 只走合法着法
    RandomAI rnd(7);
    for (int k = 0; k < 20; k++) {
        OthelloGame g(8);
        while (!g.isOver()) {
            auto legal = g.legalMoves();
            auto m = rnd.chooseMove(g);
            if (legal.empty()) {
                CHECK(g.pass().empty());
                continue;
            }
            CHECK(std::find(legal.begin(), legal.end(), m) != legal.end());
            CHECK(g.place(m.first, m.second).empty());
        }
    }

    // 二级 AI 对一级 AI：双方各先手 10 局，规则 AI 应稳定获胜
    int heuristicWins = 0;
    for (int k = 0; k < 40; k++) {
        RandomAI easy(100 + k);
        HeuristicAI hard;
        Stone hardColor = (k % 2 == 0) ? BLACK : WHITE;
        OthelloGame g(8);
        Stone winner = (hardColor == BLACK) ? playAIGame(g, hard, easy) : playAIGame(g, easy, hard);
        if (winner == hardColor) heuristicWins++;
    }
    std::printf("  二级 AI 对比一级 AI：40 局胜 %d 局\n", heuristicWins);
    CHECK(heuristicWins >= 34);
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

static void testAccounts() {
    const char* file = "/tmp/bigwork_accounts.txt";
    std::remove(file);
    AccountStore store(file);
    CHECK(!store.registerAccount("", "x").ok);
    CHECK(!store.registerAccount("a b", "x").ok);  // 用户名不能含空白
    CHECK(!store.registerAccount("alice", "").ok);
    CHECK(store.registerAccount("alice", "pw1").ok);
    CHECK(!store.registerAccount("alice", "pw2").ok);  // 重名

    Account* a = nullptr;
    CHECK(!store.login("alice", "wrong", &a).ok);
    CHECK(!store.login("bob", "pw1", &a).ok);
    CHECK(store.login("alice", "pw1", &a).ok && a && a->username == "alice");
    CHECK(a->games == 0 && a->wins == 0);

    store.recordResult("alice", true);
    store.recordResult("alice", false);
    store.recordResult("nobody", true);  // 不存在的账号忽略

    AccountStore reopened(file);  // 重新打开验证写盘
    const Account* b = reopened.find("alice");
    CHECK(b && b->games == 2 && b->wins == 1);
    CHECK(b->passwordHash != "pw1");  // 不存明文
}

static void testRecordingAndReplay() {
    const char* file = "/tmp/bigwork_recording.sav";
    GameSession s;
    s.setPlayer(BLACK, PlayerInfo{PlayerKind::Account, "alice", nullptr});
    s.setPlayer(WHITE, PlayerInfo{PlayerKind::AI, "", makeAI(2)});
    CHECK(s.start("othello", 8).ok);
    CHECK(s.place(2, 3).ok);                                  // 黑
    auto m1 = s.game()->legalMoves().front();                 // 白
    CHECK(s.place(m1.first, m1.second).ok);
    auto m2 = s.game()->legalMoves().front();                 // 黑
    CHECK(s.place(m2.first, m2.second).ok);
    CHECK(s.frames().size() == 4);  // 开局 + 3 手
    CHECK(s.save(file).ok);
    CHECK(s.undo().ok);
    CHECK(s.frames().size() == 3);  // 悔棋同时回退录像帧

    ReplaySession rp;
    CHECK(rp.open(file).ok);
    CHECK(rp.frameCount() == 4);
    CHECK(rp.title().find("alice") != std::string::npos);
    CHECK(rp.title().find("规则AI") != std::string::npos);
    CHECK(rp.next().ok && rp.index() == 1);
    CHECK(rp.game()->moveCount() == 1);
    CHECK(rp.seek(3).ok && rp.game()->moveCount() == 3);
    CHECK(!rp.next().ok);
    CHECK(!rp.seek(4).ok);
    CHECK(rp.game()->board().get(2, 3) == BLACK);
    CHECK(!rp.open("/nonexistent.sav").ok);
}

// 旧版存档只有一帧，没有玩家段；新代码必须能照旧读取
static void testLegacySaveCompatibility() {
    const char* file = "/tmp/bigwork_legacy.sav";
    {
        GomokuGame g(9);
        std::ofstream(file) << "";
        std::ofstream out(file);
        g.makeMemento().writeTo(out);
    }
    Recording rec;
    {
        std::ifstream in(file);
        CHECK(rec.readFrom(in));
    }
    CHECK(rec.frameCount() == 1);
    CHECK(rec.blackName == "游客" && rec.whiteName == "游客");

    GameSession s;
    CHECK(s.load(file).ok);
    CHECK(s.game()->type() == "gomoku" && s.game()->size() == 9);
    CHECK(s.frames().size() == 1);

    ReplaySession rp;
    CHECK(rp.open(file).ok && rp.frameCount() == 1);
}

static void testStatsAndPlayers() {
    const char* acc = "/tmp/bigwork_stats.txt";
    std::remove(acc);
    AccountStore store(acc);
    CHECK(store.registerAccount("alice", "pw").ok);
    CHECK(store.registerAccount("bob", "pw").ok);

    GameSession s;
    s.setAccountStore(&store);
    s.setPlayer(BLACK, PlayerInfo{PlayerKind::Account, "alice", nullptr});
    s.setPlayer(WHITE, PlayerInfo{PlayerKind::Account, "bob", nullptr});
    CHECK(s.start("othello", 8).ok);
    CHECK(!s.isAI(BLACK) && !s.isAI(WHITE));
    CHECK(s.player(BLACK).label() == "alice");
    CHECK(s.place(2, 3).ok);
    CHECK(s.resign().ok);  // 白方认输，黑方 alice 胜
    CHECK(store.find("alice")->games == 1 && store.find("alice")->wins == 1);
    CHECK(store.find("bob")->games == 1 && store.find("bob")->wins == 0);
    CHECK(s.frames().back().gameOver);  // 终局也进入录像

    GameSession ai;
    ai.setPlayer(BLACK, PlayerInfo{PlayerKind::AI, "", makeAI(1)});
    CHECK(ai.isAI(BLACK) && !ai.isAI(WHITE));
    CHECK(ai.player(BLACK).label() == "随机AI");
    CHECK(ai.player(WHITE).label() == "游客");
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
    testOthelloInitialAndFlip();
    testOthelloForcedPass();
    testOthelloEndByScore();
    testAI();
    testSession();
    testSaveLoad();
    testAccounts();
    testRecordingAndReplay();
    testLegacySaveCompatibility();
    testStatsAndPlayers();
    testParser();
    testConsoleClient();
    std::printf("通过 %d 项，失败 %d 项\n", passed, failed);
    return failed == 0 ? 0 : 1;
}
